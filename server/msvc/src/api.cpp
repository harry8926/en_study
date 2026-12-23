#include "reading.h"
namespace ep {
J parseJson(const string &v) {
    J j;
    string error;
    string::const_iterator it = picojson::parse(j, v.begin(), v.end(), &error);
    check(error.empty() && v.find_first_not_of(" \t\r\n", it - v.begin()) == string::npos, "Invalid JSON.");
    return j;
}
string text(const J &j, size_t limit, bool optional) {
    check(j.is<string>(), "Expected text.");
    string value = j.get<string>();
    size_t units = 0;
    for (size_t i = 0; i < value.size(); ++i) {
        unsigned char c = value[i];
        check(c >= 32, "Remove control characters.");
        if ((c & 192) != 128)
            units += c >= 240 ? 2 : 1;
    }
    check(units <= limit, "Text too long.");
    size_t first = value.find_first_not_of(' ');
    if (first == string::npos) {
        check(optional, "Text required.");
        return "";
    }
    return value.substr(first, value.find_last_not_of(' ') - first + 1);
}
string identifier(const string &v) {
    check(!v.empty() && v[0] != '0' && v.find_first_not_of("0123456789") == string::npos &&
              (v.size() < 10 || (v.size() == 10 && v <= "2147483647")),
          "Invalid ID.");
    return v;
}
int integer(const J &j, int low, int high) {
    check(j.is<double>());
    double d = j.get<double>();
    check(d >= low && d <= high && floor(d) == d);
    return int(d);
}
string flag(const J &j) {
    check(j.is<bool>(), "Expected true or false.");
    return j.get<bool>() ? "1" : "0";
}
Context::Context(const Request &req) : method(req.method) {
    istringstream route(req.path.substr(5));
    string part;
    while (getline(route, part, '/')) {
        check(!part.empty());
        path.push_back(part);
    }
    check(!path.empty(), "Route not found.", 404);
    if (method == "POST" || method == "PUT" || method == "PATCH") {
        string mime = req.contentType.substr(0, req.contentType.find(';'));
        while (!mime.empty() && mime[mime.size() - 1] == ' ')
            mime.resize(mime.size() - 1);
        for (size_t i = 0; i < mime.size(); ++i)
            mime[i] = (char)tolower((unsigned char)mime[i]);
        check(mime == "application/json", "Expected JSON.");
        body = parseJson(req.body);
        check(body.is<O>(), "Expected JSON object.");
    }
}
Response Context::dispatch(Request &req) {
    const string &section = path[0];
    if (section == "login" && method == "POST" && path.size() == 1) {
        req.actor = "unverified:" + userName(body.get("username"));
        J result = login(db, body, req.peer);
        req.actor = s(result.get("username"));
        return result;
    }
    check(req.auth.size() == 71 && req.auth.substr(0, 7) == "Bearer ", "Please sign in.", 401);
    string hash = sql(digest(req.auth.substr(7)));
    user = db.one("SELECT u.id,u.username,COALESCE(p.privilege,u.role) AS access_role FROM sessions x JOIN "
                  "users u ON u.id=x.user_id LEFT JOIN staff_access p ON p.user_id=u.id WHERE "
                  "x.expires>UTC_TIMESTAMP() AND u.active=1 AND x.token_hash=" +
                  hash);
    check(!missing(user), "Sign in again to continue.", 401);
    req.actor = s(user.get("username"));
    uid = s(user.get("id"));
    role = s(user.get("access_role"));
    if ((section == "profile" || section == "password") && path.size() == 1)
        return profile(section, hash, req.peer);
    if (section == "session" && method == "DELETE" && path.size() == 1) {
        db.query("DELETE FROM sessions WHERE token_hash=" + hash);
        return ok();
    }
    if (section == "materials" && method == "GET" && path.size() == 1)
        return J(db.query("SELECT * FROM materials ORDER BY id DESC"));
    if (section == "tests" && method == "GET" && path.size() == 1) {
        A rows = db.query(
            "SELECT a.id,t.id AS test_id,t.title,EXISTS(SELECT 1 FROM face_tests WHERE test_id=t.id) AS face_required,s.class_name,s.minutes,w.start_at,w.end_at,a.stage,JSON_UNQUOTE(JSON_EXTRACT(t.prompts,'$[0]')) AS sample,JSON_LENGTH(t.prompts) AS "
            "total FROM attempts a JOIN tests t ON t.id=a.test_id LEFT JOIN test_schedule w ON w.test_id=t.id LEFT JOIN test_settings s ON "
            "s.test_id=t.id WHERE a.user_id=" +
            uid + " AND t.is_open=1 ORDER BY a.id DESC");
        for (size_t i = 0; i < rows.size(); ++i) {
            O& item = rows[i].get<O>();
            item["language"] = str(readingLanguage(s(item["sample"])));
            item.erase("sample");
        }
        return J(rows);
    }
    if (section == "attempts" && path.size() == 3) {
        const string &op = path[2];
        if (op == "face" && method == "POST") {
            verifyFace(identifier(path[1]), hash);
            return ok();
        }
        if ((op == "clock" && method == "GET") || (op == "incidents" && method == "POST")) {
            string aid = identifier(path[1]);
            J row = db.one("SELECT a.stage,t.is_open,w.start_at,w.end_at,CAST(UNIX_TIMESTAMP(CURRENT_TIMESTAMP(3))*1000 AS SIGNED) AS server_ms,CAST(UNIX_TIMESTAMP(c.deadline)*1000 AS SIGNED) AS deadline_ms FROM attempts a JOIN tests t ON t.id=a.test_id LEFT JOIN test_schedule w ON w.test_id=t.id LEFT JOIN attempt_clocks c ON c.attempt_id=a.id WHERE a.id=" + aid + " AND a.user_id=" + uid);
            check(!missing(row), "No such assignment.", 404);
            if (op == "clock") {
                string stage = s(row.get("stage"));
                if (num(row.get("is_open")) && (stage == "started" || stage == "received"))
                    db.query("INSERT INTO test_presence(attempt_id,last_seen) VALUES(" + aid + ",UTC_TIMESTAMP(3)) ON DUPLICATE KEY UPDATE last_seen=VALUES(last_seen),notified=0");
                return row;
            }
            string event = text(body.get("event"), 32);
            const string allowed = "|connection_lost|connection_restored|microphone_lost|headphones_lost|camera_lost|record_error|save_error|submit_error|request_error|left|client_exit|device_check_error|";
            check(event.find('|') == string::npos && allowed.find("|" + event + "|") != string::npos,
                  "Invalid incident.");
            int at = integer(body.get("at"), 1, 2147483647);
            if (event == "left" || event == "client_exit")
                db.query("DELETE FROM test_presence WHERE attempt_id=" + aid);
            req.action = " " + event + " at=" + dec(at);
            return ok();
        }
        check((method == "POST" && (op == "enter" || op == "status" || op == "result")) ||
                  (method == "PUT" && op == "answers"),
              "Invalid endpoint.", 404);
        string aid = identifier(path[1]);
        check(missing(db.one("SELECT a.id FROM attempts a JOIN face_tests f ON f.test_id=a.test_id "
            "LEFT JOIN face_passes p ON p.attempt_id=a.id AND p.token_hash=" + hash +
            " WHERE p.attempt_id IS NULL AND a.id=" + aid + " AND a.user_id=" + uid)),
            "Face authentication required. Enter the test using the Windows camera dialog.", 403);
        J result = attempt(db, aid, uid, op, body);
        if (op == "status")
            req.action = " " + s(result.get("stage"));
        return result;
    }
    check(section == "admin" && path.size() >= 2, "Not found.", 404);
    const string &page = path[1];
    check(role == "admin" || role == "teacher" ||
              (role == "viewer" && method == "GET" &&
               (page == "monitor" || page == "logs" || page == "tests" || page == "reports")),
          "Insufficient privileges.", 403);
    if (page == "staff" || page == "users")
        return accounts(page == "staff");
    if (page == "materials")
        return materials();
    if (page == "tests") {
        J result = tests();
        if (method == "PATCH")
            req.action = body.contains("archived") ? (body.get("archived").get<bool>() ? " archive" : " restore")
                                                   : (body.get("open").get<bool>() ? " open" : " close");
        return result;
    }
    if (method == "GET" && (page == "logs" || page == "monitor"))
        return monitor();
    if (method == "GET" && page == "reports")
        return report();
    throw Error(404, "Not found.");
}
Response failure(int status, const string &message) {
    O err;
    err["error"] = str(message);
    Response r((J(err)));
    r.status = status;
    return r;
}
static Response respond(const string &root, Request &req) {
    try {
        check(req.body.size() <= 65536, "Request too large.", 413);
        if (req.path.compare(0, 5, "/api/") == 0) {
            Context ctx(req);
            return ctx.dispatch(req);
        }
        const string file = req.path == "/" ? "index.html" : req.path.substr(1);
        check(req.method == "GET" && !file.empty() &&
                  file.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-./") == string::npos &&
                  file.find("..") == string::npos && file[0] != '/',
              "Not found.", 404);
        Response r;
        if (file == "index.html")
            r.mime = "text/html; charset=utf-8";
        else if (file == "icon.png")
            r.mime = "image/png";
        else if (file == "style.css")
            r.mime = "text/css; charset=utf-8";
        else if (file == "app.js" ||
                 (file.substr(0, 3) == "js/" && file.size() > 6 && file.substr(file.size() - 3) == ".js"))
            r.mime = "application/javascript; charset=utf-8";
        else
            throw Error(404, "Not found.");
        r.body = readFile(root + "/frontend/" + file);
        return r;
    } catch (const Error &e) {
        return failure(e.status, e.what());
    } catch (...) {
        return failure(500, "Server error.");
    }
}
Response serve(const string &root, Request &req) {
    return logged(req, respond(root, req));
}
} // namespace ep
