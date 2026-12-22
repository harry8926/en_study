#pragma once
#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <set>
#include <vector>
#include <stdint.h>
#define PICOJSON_USE_RVALUE_REFERENCE 0
#define PICOJSON_ASSERT(x)                                                                                   \
    do {                                                                                                     \
        if (!(x))                                                                                            \
            throw std::runtime_error("Invalid JSON type");                                                   \
    } while (0)
#include "../../../client/include/picojson.h"

namespace ep {
using namespace std;
typedef picojson::value J;
typedef picojson::object O;
typedef picojson::array A;
typedef vector<string> Parts;
inline J str(const string &s) { return J(s); }
inline J n(int value) { return J(double(value)); }
inline bool missing(const J &j) { return j.is<picojson::null>(); }
inline string s(const J &j) { return missing(j) ? "" : j.to_str(); }
inline int num(const J &j) { return j.is<double>() ? int(j.get<double>()) : 0; }
inline string dec(int i) {
    ostringstream out;
    out << i;
    return out.str();
}
struct Error : runtime_error {
    int status;
    Error(int code, const string &msg) : runtime_error(msg), status(code) {}
};
inline void check(bool valid, const string &msg = "Invalid request.", int code = 400) {
    if (!valid)
        throw Error(code, msg);
}
inline J ok() {
    O out;
    out["ok"] = J(true);
    return J(out);
}
inline J created(int id) {
    O out;
    out["id"] = n(id);
    return J(out);
}
string env(const char *key, const string &fallback = "");
void loadConfig(const string &file);
string dbSetting(const string &key, const string &fallback = "");
string readFile(const string &path);
string hex(const unsigned char *data, size_t len);
string sql(const string &value);
J parseJson(const string &value);
string text(const J &j, size_t limit, bool optional = false);
string identifier(const string &value);
int integer(const J &j, int low, int high);
string flag(const J &j);
string userName(const J &j);
string passwordHash(const string &password, const string &salt = "");
string randomToken(size_t count);
string digest(const string &token);
void startLibraries();
void initialize(const string &root);
struct DB {
    void *handle;
    int last, affected;
    DB();
    ~DB();
    A query(const string &sql);
    J one(const string &sql);

  private:
    DB(const DB &);
    DB &operator=(const DB &);
};
struct Transaction {
    DB &db;
    bool done;
    Transaction(DB &d) : db(d), done(false) { db.query("START TRANSACTION"); }
    void commit() {
        db.query("COMMIT");
        done = true;
    }
    ~Transaction() {
        if (!done)
            try {
                db.query("ROLLBACK");
            } catch (...) {
            }
    }
};
struct Response {
    int status;
    string body, mime, filename;
    Response() : status(200), mime("application/json; charset=utf-8") {}
    Response(const J &result)
        : status(200), body(result.serialize()), mime("application/json; charset=utf-8") {}
};
struct Request {
    string method, path, auth, body, peer, contentType, realIp, actor, action;
};
enum Level { Debug, Info, ErrorLevel, Fatal };
void startLog(const string &root);
void logEvent(Level level, const string &what, const string &who = "server", const string &ip = "-");
Response logged(const Request &req, const Response &response);
void enrollFace(DB&, const string&, const J&);
struct Context {
    DB db;
    J user, body;
    string uid, role, method;
    Parts path;
    Context(const Request &req);
    Response dispatch(Request &req);
    void verifyFace(const string&, const string&);
    J accounts(bool staff);
    J profile(const string &section, const string &sessionHash, const string &peer);
    J materials();
    J tests();
    J monitor();
    Response report();
};
J login(DB &db, const J &body, const string &peer);
J attempt(DB &db, const string &aid, const string &uid, const string &op, const J &body);
void sweep();
int evaluate(const A &prompts, const A &answers, A &details, bool finalScore);
Response serve(const string &root, Request &request);
Response failure(int status, const string &message);
} // namespace ep
