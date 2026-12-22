#include "server.h"
#ifdef _WIN32
#include <winsock2.h>
#include <windows.h>
#endif
#include <mysql.h>

namespace ep {
string env(const char *key, const string &fallback) {
#ifdef _WIN32
    // The dashboard sends UTF-8. Avoid converting administrator passwords via the Windows ANSI code page.
    wstring name(key, key + strlen(key));
    DWORD length = GetEnvironmentVariableW(name.c_str(), NULL, 0);
    if (!length)
        return fallback;
    vector<wchar_t> text(length);
    DWORD count = GetEnvironmentVariableW(name.c_str(), &text[0], length);
    if (!count)
        return fallback;
    check(count < length, "Environment changed while reading settings.", 500);
    int bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, &text[0], int(count), NULL, 0, NULL, NULL);
    check(bytes > 0, "Invalid environment text.", 500);
    string value(bytes, ' ');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, &text[0], int(count), &value[0], bytes, NULL, NULL);
    return value;
#else
    const char *v = getenv(key);
    return v && *v ? v : fallback;
#endif
}
string readFile(const string &path) {
    ifstream in(path.c_str(), ios::binary);
    check(in.good(), "File not found.", 404);
    ostringstream out;
    out << in.rdbuf();
    return out.str();
}
string hex(const unsigned char *data, size_t len) {
    const char *digits = "0123456789abcdef";
    string out;
    out.reserve(len * 2);
    for (size_t i = 0; i < len; ++i) {
        out += digits[data[i] >> 4];
        out += digits[data[i] & 15];
    }
    return out;
}
// Only validated decimal IDs, fixed SQL fragments and hex-encoded UTF-8 values enter SQL.
string sql(const string &value) {
    return "CONVERT(X'" + hex((const unsigned char *)value.data(), value.size()) +
           "' USING utf8mb4) COLLATE utf8mb4_unicode_ci";
}
DB::DB() : handle(NULL), last(0), affected(0) {
    MYSQL *c = mysql_init(NULL);
    check(c != NULL, "Database unavailable.", 503);
    unsigned timeout = 5;
    mysql_options(c, MYSQL_OPT_CONNECT_TIMEOUT, &timeout);
    string socket = dbSetting("DB_SOCKET");
    if (!mysql_real_connect(c, socket.empty() ? dbSetting("DB_HOST", "127.0.0.1").c_str() : "localhost",
                            dbSetting("DB_USER", "english").c_str(), dbSetting("DB_PASSWORD").c_str(),
                            dbSetting("DB_NAME", "english_practice").c_str(), atoi(dbSetting("DB_PORT", "3306").c_str()),
                            socket.empty() ? NULL : socket.c_str(), CLIENT_FOUND_ROWS) ||
        mysql_set_character_set(c, "utf8mb4") || mysql_query(c, "SET time_zone='+00:00'")) {
        cerr << "MySQL connection failed (" << mysql_errno(c) << ")" << endl;
        mysql_close(c);
        throw Error(503, "Check database settings.");
    }
    handle = c;
}
DB::~DB() { mysql_close((MYSQL *)handle); }
struct Result {
    MYSQL_RES *rows;
    explicit Result(MYSQL *c) : rows(mysql_store_result(c)) {}
    ~Result() {
        if (rows)
            mysql_free_result(rows);
    }
};
A DB::query(const string &statement) {
    MYSQL *c = (MYSQL *)handle;
    if (mysql_real_query(c, statement.c_str(), (unsigned long)statement.size())) {
        unsigned code = mysql_errno(c);
        if (code == 1062 || code == 1451 || code == 1452 || code == 1213)
            throw Error(409, "Conflicting record or assignment.");
        cerr << "MySQL statement failed (" << code << ")" << endl;
        throw Error(500, "Database operation failed.");
    }
    A out;
    Result r(c);
    if (!r.rows) {
        check(!mysql_field_count(c), "Database read failed.", 500);
        last = int(mysql_insert_id(c));
        affected = int(mysql_affected_rows(c));
        return out;
    }
    MYSQL_FIELD *fields = mysql_fetch_fields(r.rows);
    while (MYSQL_ROW row = mysql_fetch_row(r.rows)) {
        unsigned long *lengths = mysql_fetch_lengths(r.rows);
        O obj;
        for (unsigned i = 0; i < mysql_num_fields(r.rows); ++i) {
            string name = fields[i].name;
            J &v = obj[name];
            if (!row[i])
                continue;
            string value(row[i], lengths[i]);
            if (name == "prompts" || name == "answers" || name == "details" || name == "roster")
                v = parseJson(value);
            else if (fields[i].type == MYSQL_TYPE_DATETIME || fields[i].type == MYSQL_TYPE_TIMESTAMP) {
                value[10] = 'T';
                v = str(value + "Z");
            } else if (IS_NUM(fields[i].type))
                v = J(atof(value.c_str()));
            else
                v = str(value);
        }
        out.push_back(J(obj));
    }
    return out;
}
J DB::one(const string &q) {
    A rows = query(q);
    return rows.empty() ? J() : rows[0];
}
void initialize(const string &root) {
    DB db;
    istringstream input(readFile(root + "/backend/db/schema.sql"));
    string part;
    while (getline(input, part, ';'))
        if (part.find_first_not_of(" \t\r\n") != string::npos)
            db.query(part);
    Transaction tx(db);
    if (missing(db.one("SELECT id FROM users WHERE role='teacher' LIMIT 1 FOR UPDATE"))) {
        string name = userName(str(env("ADMIN_USER", "teacher")));
        string hash = passwordHash(env("ADMIN_PASSWORD"));
        db.query("INSERT INTO users(username,password_hash,role) VALUES(" + sql(name) + "," + sql(hash) +
                 ",'teacher')");
    }
    if (missing(db.one("SELECT user_id FROM staff_access WHERE privilege='admin' LIMIT 1 FOR UPDATE"))) {
        db.query("INSERT INTO staff_access(user_id,privilege) SELECT id,'admin' FROM users WHERE "
                 "role='teacher' AND active=1 ORDER BY id LIMIT 1");
        db.query(
            "DELETE s FROM sessions s JOIN staff_access p ON p.user_id=s.user_id WHERE p.privilege='admin'");
    }
    tx.commit();
}
} // namespace ep
