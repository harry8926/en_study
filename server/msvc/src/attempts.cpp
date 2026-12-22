#include "server.h"
namespace ep {
static Parts words(const string &value) {
    Parts out;
    string word;
    for (size_t i = 0; i < value.size(); ++i) {
        unsigned char c = value[i];
        if (c == 39)
            continue;
        if (c == 0xe2 && value.compare(i, 3, "\xe2\x80\x99") == 0) {
            i += 2;
            continue;
        }
        if (c < 128 && isalnum(c))
            word += (char)tolower(c);
        else if (!word.empty()) {
            out.push_back(word);
            word.clear();
        }
    }
    if (!word.empty())
        out.push_back(word);
    return out;
}
static int grade(const string &prompt, const string &response) {
    Parts a = words(prompt), b = words(response);
    if (a.empty())
        return 0;
    vector<int> row(b.size() + 1);
    for (size_t j = 0; j < row.size(); ++j)
        row[j] = int(j);
    for (size_t i = 0; i < a.size(); ++i) {
        int diagonal = row[0]++;
        for (size_t j = 0; j < b.size(); ++j) {
            int before = row[j + 1];
            row[j + 1] = min(1 + min(before, row[j]), diagonal + int(a[i] != b[j]));
            diagonal = before;
        }
    }
    return max(0, int(floor(100 * (1 - double(row.back()) / a.size()) + .5)));
}
int evaluate(const A &prompts, const A &answers, A &details, bool finalScore) {
    size_t count = finalScore ? prompts.size() : answers.size();
    int total = 0;
    for (size_t i = 0; i < count; ++i) {
        string response = i < answers.size() ? s(answers[i]) : "";
        int score = grade(s(prompts.at(i)), response);
        total += score;
        if (finalScore) {
            O entry;
            entry["prompt"] = prompts[i];
            entry["transcript"] = str(response);
            entry["score"] = n(score);
            details.push_back(J(entry));
        }
    }
    return count ? int(floor(double(total) / count + .5)) : 0;
}
static J remaining(DB &db, const string &id) {
    J row = db.one("SELECT GREATEST(0,CEIL(TIMESTAMPDIFF(MICROSECOND,UTC_TIMESTAMP(3),deadline)/1000)) AS ms "
                   "FROM attempt_clocks WHERE attempt_id=" +
                   id);
    return missing(row) ? J() : row.get("ms");
}
static void advance(DB &db, const string &id, string &stage, const string &next, bool expired = false) {
    if (next == stage)
        return;
    bool valid = (stage == "assigned" && next == "entered") || (stage == "entered" && next == "received") ||
                 (stage == "received" && next == "started") || (stage == "started" && next == "ended") ||
                 (stage == "ended" && next == "evaluating") || (stage == "evaluating" && next == "submitted");
    check(valid, "Invalid transition. Re-enter the room.", 409);
    db.query("UPDATE attempts SET stage=" + sql(next) + " WHERE id=" + id);
    string at =
        expired ? "(SELECT deadline FROM attempt_clocks WHERE attempt_id=" + id + ")" : "UTC_TIMESTAMP(3)";
    db.query("INSERT INTO events(attempt_id,stage,recorded) VALUES(" + id + "," + sql(next) + "," + at + ")");
    if (next == "started") {
        db.query("INSERT INTO attempt_clocks(attempt_id,student_name,deadline) SELECT "
                 "a.id,u.username,COALESCE(FROM_UNIXTIME(w.end_at),DATE_ADD(e.recorded,INTERVAL NULLIF(t.minutes,0) MINUTE)) FROM attempts a "
                 "JOIN users u ON u.id=a.user_id JOIN events e ON e.attempt_id=a.id AND e.stage='started' "
                 "LEFT JOIN test_schedule w ON w.test_id=a.test_id LEFT JOIN test_settings t ON t.test_id=a.test_id WHERE a.id=" +
                 id);
    }
    stage = next;
}
J attempt(DB &db, const string &id, const string &uid, const string &op, const J &body) {
    Transaction tx(db);
    J row = db.one(
        "SELECT a.stage,a.answers,t.title,t.prompts,t.is_open,r.score,s.minutes,w.start_at,w.end_at,c.deadline,c.timed_out FROM "
        "attempts a JOIN tests t ON t.id=a.test_id LEFT JOIN results r ON r.attempt_id=a.id LEFT JOIN "
        "test_settings s ON s.test_id=t.id LEFT JOIN test_schedule w ON w.test_id=t.id LEFT JOIN attempt_clocks c ON c.attempt_id=a.id WHERE a.id=" +
        id + " AND a.user_id=" + uid + " FOR UPDATE");
    check(!missing(row), "No such assignment.", 404);
    string stage = s(row.get("stage"));
    A answers = row.get("answers").get<A>();
    const A &prompts = row.get("prompts").get<A>();
    J score = row.get("score");
    bool timedOut = num(row.get("timed_out")) != 0;
    // Check after taking the row lock. Client submissions and the deadline worker share this transaction.
    bool expired = stage != "submitted" && !missing(row.get("deadline")) && num(remaining(db, id)) == 0;
    if (expired) {
        if (stage == "started") {
            advance(db, id, stage, "ended", true);
            timedOut = true;
            db.query("UPDATE attempt_clocks SET timed_out=1 WHERE attempt_id=" + id);
        }
        if (stage == "ended")
            advance(db, id, stage, "evaluating");
    } else if (op != "sweep" && !(stage == "submitted" && (timedOut || op == "result"))) {
        int now = num(db.one("SELECT UNIX_TIMESTAMP() AS seconds").get("seconds"));
        check(num(row.get("is_open")) != 0 && (missing(row.get("end_at")) || now < num(row.get("end_at"))), "Test closed. Ask the teacher to reopen it.", 409);
        if (op == "enter" && stage == "assigned")
            advance(db, id, stage, "entered");
        if (op == "status") {
            string next = s(body.get("stage"));
            check(next == "received" || next == "started" || next == "ended" || next == "evaluating",
                  "Unsupported stage.");
            if (next == "started") check(now >= num(row.get("start_at")), "Test has not started yet.", 409);
            if (next == "ended")
                check(answers.size() == prompts.size(), "Complete all answers first.", 409);
            advance(db, id, stage, next);
        }
        if (op == "answers") {
            check(stage == "started", "Start the test first.", 409);
            size_t index = integer(body.get("index"), 0, int(prompts.size()) - 1);
            string transcript = text(body.get("transcript"), 1500, true);
            if (index == answers.size()) {
                answers.push_back(str(transcript));
                db.query("UPDATE attempts SET answers=" + sql(J(answers).serialize()) + " WHERE id=" + id);
            } else
                check(index < answers.size() && s(answers[index]) == transcript,
                      "Answer already saved or out of order.", 409);
        }
    }
    if ((expired || op == "result") && stage != "submitted") {
        check(stage == "evaluating", "Finish the test first.", 409);
        A details;
        score = n(evaluate(prompts, answers, details, true));
        db.query("INSERT INTO results(attempt_id,score,details) VALUES(" + id + "," + s(score) + "," +
                 sql(J(details).serialize()) + ")");
        advance(db, id, stage, "submitted");
    }
    O out;
    out["id"] = n(atoi(id.c_str()));
    out["title"] = row.get("title");
    out["prompts"] = row.get("prompts");
    out["stage"] = str(stage);
    out["answered"] = n(int(answers.size()));
    out["score"] = score;
    out["minutes"] = n(num(row.get("minutes")));
    out["timed_out"] = J(timedOut);
    J clock = db.one("SELECT (SELECT FLOOR(UNIX_TIMESTAMP(recorded)) FROM events WHERE stage='started' AND attempt_id=" + id +
                     ") AS started_at,CAST(UNIX_TIMESTAMP(CURRENT_TIMESTAMP(3))*1000 AS SIGNED) AS server_ms,"
                     "(SELECT CAST(UNIX_TIMESTAMP(deadline)*1000 AS SIGNED) FROM attempt_clocks WHERE attempt_id=" + id + ") AS deadline_ms");
    out["started_at"] = clock.get("started_at");
    out["server_ms"] = clock.get("server_ms");
    out["deadline_ms"] = clock.get("deadline_ms");
    out["start_at"] = row.get("start_at");
    out["end_at"] = row.get("end_at");
    out["remaining_ms"] = stage == "started" ? remaining(db, id) : J();
    tx.commit();
    if (expired)
        logEvent(Info, "Deadline submitted attempt " + id);
    return J(out);
}
void sweep() {
    DB db;
    db.query("UPDATE tests t JOIN test_schedule w ON w.test_id=t.id SET t.is_open=0 WHERE t.is_open=1 AND w.end_at<=UNIX_TIMESTAMP()");
    A stale = db.query("SELECT p.attempt_id,u.username FROM test_presence p JOIN attempts a ON a.id=p.attempt_id JOIN users u ON a.user_id=u.id JOIN tests t ON t.id=a.test_id WHERE t.is_open=1 AND a.stage IN ('started','received') AND p.notified=0 AND p.last_seen<UTC_TIMESTAMP(3)-INTERVAL 12 SECOND");
    for (size_t i = 0; i < stale.size(); ++i) {
        string id = s(stale[i].get("attempt_id"));
        db.query("UPDATE test_presence SET notified=1 WHERE notified=0 AND last_seen<UTC_TIMESTAMP(3)-INTERVAL 12 SECOND AND attempt_id=" + id);
        if (db.affected) logEvent(ErrorLevel, "Heartbeat lost for attempt " + id, s(stale[i].get("username")));
    }
    A rows =
        db.query("SELECT a.id,a.user_id FROM attempt_clocks c JOIN attempts a ON a.id=c.attempt_id WHERE "
                 "c.deadline<=UTC_TIMESTAMP(3) AND a.stage<>'submitted' ORDER BY c.deadline LIMIT 100");
    for (size_t i = 0; i < rows.size(); ++i)
        attempt(db, s(rows[i].get("id")), s(rows[i].get("user_id")), "sweep", J());
}
} // namespace ep
