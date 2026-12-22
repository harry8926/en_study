#include "server.h"
#include <iomanip>
namespace ep {
J Context::monitor() {
    if (path[1] == "logs" && path.size() == 2)
        return J(db.query(
            "SELECT a.id,s.class_name,COALESCE(c.student_name,u.username) AS student_name,t.title,a.stage,"
            "b.recorded AS started_at,e.recorded AS ended_at,c.timed_out,r.score FROM attempts a "
            "JOIN events b ON b.attempt_id=a.id AND b.stage='started' "
            "LEFT JOIN events e ON e.attempt_id=a.id AND e.stage='ended' "
            "JOIN users u ON u.id=a.user_id JOIN tests t ON t.id=a.test_id "
            "LEFT JOIN test_settings s ON s.test_id=t.id LEFT JOIN attempt_clocks c ON c.attempt_id=a.id "
            "LEFT JOIN results r ON r.attempt_id=a.id ORDER BY b.recorded DESC,a.id DESC"));
    check(path[1] == "monitor" && path.size() <= 3);
    if (path.size() == 3) {
        string id = identifier(path[2]);
        O out;
        out["events"] =
            J(db.query("SELECT stage,recorded FROM events WHERE attempt_id=" + id + " ORDER BY id"));
        out["result"] = db.one("SELECT * FROM results WHERE attempt_id=" + id);
        return J(out);
    }
    A rows = db.query(
        "SELECT a.id,a.test_id,t.title,s.class_name,u.username,a.stage,a.updated,JSON_LENGTH(a.answers) AS "
        "answered,"
        "JSON_LENGTH(t.prompts) AS total,r.score,IF(r.score IS NULL AND "
        "JSON_LENGTH(a.answers)>0,a.answers,NULL) AS answers,"
        "IF(r.score IS NULL AND JSON_LENGTH(a.answers)>0,t.prompts,NULL) AS prompts "
        "FROM attempts a JOIN tests t ON t.id=a.test_id LEFT JOIN test_settings s ON s.test_id=t.id JOIN "
        "users u ON u.id=a.user_id "
        "LEFT JOIN results r ON r.attempt_id=a.id LEFT JOIN test_archives h ON h.test_id=t.id WHERE "
        "h.test_id IS NULL ORDER BY u.username,t.id DESC");
    for (size_t i = 0; i < rows.size(); ++i) {
        O &row = rows[i].get<O>();
        A unused;
        row["live_score"] = J();
        if (!missing(row["answers"]))
            row["live_score"] = n(evaluate(row["prompts"].get<A>(), row["answers"].get<A>(), unused, false));
        row.erase("prompts");
        row.erase("answers");
    }
    return J(rows);
}
static J timeTaken(const J &seconds) {
    if (missing(seconds))
        return J();
    int t = max(0, num(seconds));
    ostringstream out;
    out << setfill('0') << setw(2) << t / 3600 << ":" << setw(2) << t / 60 % 60 << ":" << setw(2) << t % 60;
    return str(out.str());
}
Response download(const J &test, const A &students, const string &format);
Response Context::report() {
    check(path.size() == 3 || path.size() == 4);
    string tid = identifier(path[2]);
    A rows =
        db.query("SELECT t.id AS "
                 "test_id,t.title,t.is_open,s.class_name,h.archived_at,a.id,a.stage,c.timed_out,r.score,"
                 "COALESCE(c.student_name,JSON_UNQUOTE(JSON_EXTRACT(h.roster,CONCAT('$.',JSON_QUOTE(CAST(a."
                 "id AS CHAR))))),u.username) AS student_name,"
                 "b.recorded AS started_at,e.recorded AS "
                 "ended_at,TIMESTAMPDIFF(SECOND,b.recorded,COALESCE(e.recorded,h.archived_at,UTC_TIMESTAMP(3)"
                 ")) AS elapsed "
                 "FROM tests t JOIN attempts a ON a.test_id=t.id JOIN users u ON u.id=a.user_id "
                 "LEFT JOIN test_settings s ON s.test_id=t.id LEFT JOIN test_archives h ON h.test_id=t.id "
                 "LEFT JOIN attempt_clocks c ON c.attempt_id=a.id LEFT JOIN results r ON r.attempt_id=a.id "
                 "LEFT JOIN events b ON b.attempt_id=a.id AND b.stage='started' LEFT JOIN events e ON "
                 "e.attempt_id=a.id AND e.stage='ended' "
                 "WHERE t.id=" +
                 tid + " ORDER BY r.score DESC,student_name,a.id");
    check(!rows.empty(), "Test not found.", 404);
    O test, totals, out;
    A students;
    const J &first = rows[0];
    bool open = num(first.get("is_open")) != 0;
    test["id"] = first.get("test_id");
    test["title"] = first.get("title");
    test["class_name"] = first.get("class_name");
    test["archived_at"] = first.get("archived_at");
    test["state"] = str(open ? "Open" : missing(test["archived_at"]) ? "Closed" : "Archived");
    int attended = 0, submitted = 0, rank = 0, last = -1;
    for (size_t i = 0; i < rows.size(); ++i) {
        const J &r = rows[i];
        O item;
        item["id"] = r.get("id");
        item["student"] = r.get("student_name");
        item["stage"] = r.get("stage");
        item["started_at"] = r.get("started_at");
        item["ended_at"] = r.get("ended_at");
        item["duration"] = timeTaken(r.get("elapsed"));
        bool present = !missing(item["started_at"]);
        if (present)
            ++attended;
        item["attendance"] = str(present ? "Attended" : open ? "Pending" : "Absent");
        item["timed_out"] = J(num(r.get("timed_out")) != 0);
        item["score"] = r.get("score");
        item["rank"] = J();
        if (!missing(item["score"])) {
            ++submitted;
            if (last != num(item["score"]))
                rank = submitted;
            last = num(item["score"]);
            item["rank"] = n(rank);
        }
        students.push_back(J(item));
    }
    if (path.size() == 4)
        return download(J(test), students, path[3]);
    int total = int(rows.size());
    totals["assigned"] = n(total);
    totals["submitted"] = n(submitted);
    totals["attended"] = n(attended);
    totals["absent"] = n(open ? 0 : total - attended);
    totals["pending"] = n(open ? total - attended : 0);
    out["totals"] = J(totals);
    out["test"] = J(test);
    out["students"] = J(students);
    return J(out);
}
} // namespace ep
