#include "reading.h"
namespace ep {
J Context::materials() {
    bool create = method == "POST" && path.size() == 2;
    string target = create ? "" : identifier(path.size() == 3 ? path[2] : "");
    if (method == "DELETE")
        db.query("DELETE FROM materials WHERE id=" + target);
    else {
        check(create || method == "PUT");
        string title = sql(text(body.get("title"), 80)), sentence = text(body.get("sentence"), 240);
        check(!readingLanguage(sentence).empty(), "Enter an English, Russian or Mandarin sentence.");
        string notes = sql(body.contains("notes") ? text(body.get("notes"), 600, true) : "");
        string fields = "title=" + title + ",sentence=" + sql(sentence) + ",notes=" + notes;
        if (create) {
            db.query("INSERT INTO materials SET " + fields);
            return created(db.last);
        }
        db.query("UPDATE materials SET " + fields + " WHERE id=" + target);
    }
    check(db.affected != 0, "Material not found.", 404);
    return ok();
}
static Parts selected(const J &input) {
    check(input.is<A>());
    const A &values = input.get<A>();
    check(!values.empty() && values.size() <= 100, "Select 1 to 100 items.");
    Parts ids;
    set<string> seen;
    for (size_t i = 0; i < values.size(); ++i) {
        string id = dec(integer(values[i], 1, 2147483647));
        check(seen.insert(id).second, "Duplicate ID.");
        ids.push_back(id);
    }
    return ids;
}
static string listOf(const Parts &ids) {
    string out;
    for (size_t i = 0; i < ids.size(); ++i) {
        if (i)
            out += ",";
        out += ids[i];
    }
    return out;
}
static J assign(DB &db, const J &b) {
    Parts cards = selected(b.get("materials")), students = selected(b.get("students"));
    string minutes = dec(b.contains("minutes") ? integer(b.get("minutes"), 0, 1440) : 0);
    int start = b.contains("start_at") ? integer(b.get("start_at"), 1, 2147483647) : 0;
    int end = b.contains("end_at") ? integer(b.get("end_at"), 1, 2147483647) : 0;
    check(!end || minutes == "0", "Choose an end time or a duration.");
    if (start && minutes != "0") {
        int duration = atoi(minutes.c_str()) * 60;
        check(start <= 2147483647 - duration, "Invalid end time.");
        end = start + duration;
    }
    check(!end || end > start, "End must be after start.");
    string group = b.contains("class_name") ? text(b.get("class_name"), 80, true) : "";
    string title = text(b.get("title"), 80);
    A rows = db.query("SELECT id,sentence FROM materials WHERE id IN (" + listOf(cards) + ")");
    check(rows.size() == cards.size() &&
              db.query("SELECT id FROM users WHERE role='student' AND active=1 AND id IN (" +
                       listOf(students) + ") FOR UPDATE")
                      .size() == students.size(),
          "Check materials and active students.");
    O lookup;
    for (size_t i = 0; i < rows.size(); ++i)
        lookup[s(rows[i].get("id"))] = rows[i].get("sentence");
    A prompts;
    for (size_t i = 0; i < cards.size(); ++i)
        prompts.push_back(lookup[cards[i]]);
    const string language = readingLanguage(s(prompts.front()));
    for (size_t i = 1; i < prompts.size(); ++i)
        check(readingLanguage(s(prompts[i])) == language, "Select one language per test.");
    db.query("INSERT INTO tests(title,prompts) VALUES(" + sql(title) + "," + sql(J(prompts).serialize()) +
             ")");
    int id = db.last;
    string tid = dec(id);
    db.query("INSERT INTO test_settings(test_id,class_name,minutes) VALUES(" + tid + "," + sql(group) + "," +
             minutes + ")");
    db.query("INSERT INTO test_schedule(test_id,start_at,end_at) VALUES(" + tid + "," +
             (start ? dec(start) : "NULL") + "," + (end ? dec(end) : "NULL") + ")");
    if (b.contains("face_required") && flag(b.get("face_required")) == "1") {
        check(db.query("SELECT user_id FROM face_enrollments WHERE user_id IN (" + listOf(students) +
                       ")").size() == students.size(), "Enroll a face photo for every selected student first.");
        db.query("INSERT INTO face_tests(test_id) VALUES(" + tid + ")");
    }
    string values;
    for (size_t i = 0; i < students.size(); ++i) {
        if (i)
            values += ",";
        values += "(" + tid + "," + students[i] + ",'[]')";
    }
    db.query("INSERT INTO attempts(test_id,user_id,answers) VALUES " + values);
    return created(id);
}
J Context::tests() {
    if (method == "GET" && path.size() == 2) {
        string columns = "SELECT t.id,t.title,t.is_open,EXISTS(SELECT 1 FROM face_tests WHERE test_id=t.id) AS face_required,s.class_name,s.minutes,w.start_at,w.end_at,h.archived_at,h.archived_by";
        if (role != "viewer")
            columns += ",t.prompts";
        return J(db.query(columns + " FROM tests t LEFT JOIN test_schedule w ON w.test_id=t.id LEFT JOIN test_settings s ON s.test_id=t.id LEFT JOIN "
                                    "test_archives h ON h.test_id=t.id ORDER BY t.id DESC"));
    }
    Transaction tx(db);
    if (method == "POST" && path.size() == 2) {
        J result = assign(db, body);
        tx.commit();
        return result;
    }
    check(path.size() == 3 && (method == "PATCH" || method == "DELETE"));
    string tid = identifier(path[2]);
    J test = db.one("SELECT is_open FROM tests WHERE id=" + tid + " FOR UPDATE");
    check(!missing(test), "Test not found.", 404);
    bool open = num(test.get("is_open")) != 0;
    bool archived =
        !missing(db.one("SELECT test_id FROM test_archives WHERE test_id=" + tid + " FOR UPDATE"));
    if (method == "DELETE") {
        check(!open && !archived &&
                  missing(db.one("SELECT id FROM attempts WHERE test_id=" + tid +
                                 " AND stage<>'assigned' FOR UPDATE")),
              "Only unused closed tests can be deleted.", 409);
        db.query("DELETE FROM tests WHERE id=" + tid);
    } else if (body.contains("archived")) {
        bool archive = flag(body.get("archived")) == "1";
        check(!open && !body.contains("open"), "Close this test first.", 409);
        if (archive && !archived) {
            A rows =
                db.query("SELECT a.id,u.username,a.stage,c.deadline FROM attempts a JOIN users u ON "
                         "u.id=a.user_id LEFT JOIN attempt_clocks c ON c.attempt_id=a.id WHERE a.test_id=" +
                         tid + " FOR UPDATE");
            O roster;
            for (size_t i = 0; i < rows.size(); ++i) {
                const J &r = rows[i];
                check(missing(r.get("deadline")) || s(r.get("stage")) == "submitted",
                      "Wait for timed submissions.", 409);
                roster[s(r.get("id"))] = r.get("username");
            }
            db.query("INSERT INTO test_archives(test_id,archived_by,roster) VALUES(" + tid + "," +
                     sql(s(user.get("username"))) + "," + sql(J(roster).serialize()) + ")");
        } else if (!archive && archived)
            db.query("DELETE FROM test_archives WHERE test_id=" + tid);
    } else {
        check(!archived, "Restore the archived test first.", 409);
        string next = flag(body.get("open"));
        if (next == "1")
            check(missing(db.one("SELECT test_id FROM test_schedule WHERE end_at<=UNIX_TIMESTAMP() AND test_id=" + tid)),
                  "The scheduled end has passed.", 409);
        db.query("UPDATE tests SET is_open=" + next + " WHERE id=" + tid);
        if (next == "0")
            db.query("UPDATE attempt_clocks c JOIN attempts a ON a.id=c.attempt_id SET c.deadline=LEAST(COALESCE(c.deadline,UTC_TIMESTAMP(3)),UTC_TIMESTAMP(3)) WHERE a.stage<>'submitted' AND a.test_id=" + tid);
    }
    tx.commit();
    return ok();
}
} // namespace ep
