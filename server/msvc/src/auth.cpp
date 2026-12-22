#include "server.h"
#ifdef _WIN32
#include <windows.h>
#else
#include <mutex>
#endif
extern "C" {
int sodium_init(void);
void randombytes_buf(void *, size_t);
int sodium_memcmp(const void *, const void *, size_t);
int crypto_hash_sha256(unsigned char *, const unsigned char *, unsigned long long);
int crypto_pwhash_scryptsalsa208sha256_ll(const unsigned char *, size_t, const unsigned char *, size_t,
                                          uint64_t, uint32_t, uint32_t, unsigned char *, size_t);
}
namespace ep {
#ifdef _WIN32
static CRITICAL_SECTION mutex;
struct Guard {
    Guard() { EnterCriticalSection(&mutex); }
    ~Guard() { LeaveCriticalSection(&mutex); }
};
#else
static std::mutex loginLock;
struct Guard {
    std::lock_guard<std::mutex> lock;
    Guard() : lock(loginLock) {}
};
#endif
void startLibraries() {
#ifdef _WIN32
    InitializeCriticalSection(&mutex);
#endif
    check(sodium_init() >= 0, "Cannot initialize libsodium.", 500);
}
string randomToken(size_t count) {
    unsigned char bytes[32];
    check(count <= 32);
    randombytes_buf(bytes, count);
    return hex(bytes, count);
}
string digest(const string &token) {
    unsigned char hash[32];
    crypto_hash_sha256(hash, (const unsigned char *)token.data(), token.size());
    return hex(hash, 32);
}
string passwordHash(const string &password, const string &provided) {
    size_t units = 0;
    for (size_t i = 0; i < password.size(); ++i) {
        unsigned char c = password[i];
        if ((c & 192) != 128)
            units += c >= 240 ? 2 : 1;
    }
    check(units >= 10 && units <= 128, "Use a password of 10 to 128 characters.");
    string salt = provided.empty() ? randomToken(16) : provided;
    unsigned char key[64];
    // Same salt text, scrypt cost and encoding as backend/services/passwords.js.
    check(crypto_pwhash_scryptsalsa208sha256_ll((const unsigned char *)password.data(), password.size(),
                                                (const unsigned char *)salt.data(), salt.size(), 16384, 8, 1,
                                                key, sizeof key) == 0,
          "Password service unavailable.", 503);
    return salt + ":" + hex(key, sizeof key);
}
string userName(const J &j) {
    check(j.is<string>());
    string name = j.get<string>();
    check(!name.empty() && name.size() <= 40 &&
              name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-") ==
                  string::npos,
          "Invalid username.");
    for (size_t i = 0; i < name.size(); ++i)
        name[i] = (char)tolower(name[i]);
    return name;
}
struct Limit {
    int count;
    time_t until;
    Limit() : count(0), until(0) {}
};
static map<string, Limit> limits;
static void throttle(const string &peer, bool success) {
    Guard guard;
    time_t now = time(NULL);
    for (map<string, Limit>::iterator it = limits.begin(); it != limits.end();)
        if (it->second.until <= now)
            limits.erase(it++);
        else
            ++it;
    Limit &limit = limits[peer];
    if (!limit.until)
        limit.until = now + 60;
    if (success) {
        if (limit.count)
            --limit.count;
    } else
        check(++limit.count <= 30, "Too many requests. Try again in a minute.", 429);
}
J login(DB &db, const J &b, const string &peer) {
    throttle(peer, false);
    string name = userName(b.get("username"));
    J user = db.one("SELECT u.*,COALESCE(p.privilege,u.role) AS access_role FROM users u LEFT JOIN "
                    "staff_access p ON p.user_id=u.id WHERE u.username=" +
                    sql(name));
    string hash = missing(user) ? string(32, '0') + ":" + string(128, '0') : s(user.get("password_hash"));
    check(b.get("password").is<string>());
    string actual = passwordHash(s(b.get("password")), hash.substr(0, 32));
    check(hash.size() == actual.size() && sodium_memcmp(hash.data(), actual.data(), hash.size()) == 0 &&
              !missing(user) && num(user.get("active")),
          "Invalid credentials.", 401);
    throttle(peer, true);
    string token = randomToken(32);
    db.query("DELETE FROM sessions WHERE expires<=UTC_TIMESTAMP()");
    // Recheck the hash in case a password reset raced verification.
    db.query("INSERT INTO sessions SELECT " + sql(digest(token)) +
             ",id,DATE_ADD(UTC_TIMESTAMP(),INTERVAL 8 HOUR) FROM users WHERE id=" +
             s(user.get("id")) + " AND active=1 AND BINARY password_hash=" + sql(hash));
    check(db.affected != 0, "Invalid credentials.", 401);
    O out;
    out["token"] = str(token);
    out["username"] = str(name);
    out["role"] = user.get("access_role");
    out["id"] = user.get("id");
    return J(out);
}
static void saveAvatar(DB &db, const string &id, const J &value) {
    check(value.is<string>(), "Choose an avatar.");
    string avatar = s(value);
    const string prefix = "data:image/jpeg;base64,/9j/";
    if (avatar != "male" && avatar != "female") {
        size_t end = avatar.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/", prefix.size());
        check(avatar.size() <= 24576 && avatar.size() > prefix.size() && avatar.find(prefix) == 0 &&
                  (end == string::npos || (end > prefix.size() && (avatar.substr(end) == "=" || avatar.substr(end) == "=="))),
              "Choose a default avatar or upload a smaller photo.");
    }
    db.query("INSERT INTO user_profiles(user_id,avatar) VALUES(" + id + "," + sql(avatar) +
             ") ON DUPLICATE KEY UPDATE avatar=VALUES(avatar)");
}
J Context::profile(const string &section, const string &sessionHash, const string &peer) {
    if (section == "profile" && method == "GET")
        return db.one("SELECT COALESCE((SELECT avatar FROM user_profiles WHERE user_id=" + uid +
                      "),'male') AS avatar");
    check(method == "PUT", "Not found.", 404);
    if (section == "profile") {
        saveAvatar(db, uid, body.get("avatar"));
        return ok();
    }
    throttle(peer, false);
    check(body.get("currentPassword").is<string>() && body.get("newPassword").is<string>());
    string current = s(body.get("currentPassword")), next = s(body.get("newPassword"));
    string hash = s(db.one("SELECT password_hash FROM users WHERE id=" + uid).get("password_hash"));
    string actual = passwordHash(current, hash.substr(0, 32));
    check(hash.size() == actual.size() && sodium_memcmp(hash.data(), actual.data(), hash.size()) == 0,
          "Incorrect current password.", 403);
    throttle(peer, true);
    check(current != next, "Choose a different password.");
    string replacement = passwordHash(next);
    Transaction tx(db);
    db.query("UPDATE users SET password_hash=" + sql(replacement) + " WHERE id=" + uid +
             " AND BINARY password_hash=" + sql(hash));
    check(db.affected != 0, "Password changed. Sign in again.", 409);
    db.query("DELETE FROM sessions WHERE user_id=" + uid + " AND token_hash<>" + sessionHash);
    tx.commit();
    return ok();
}
J Context::accounts(bool staff) {
    string kind = staff ? "'teacher'" : "'student'";
    if (staff)
        check(role == "admin", "Administrator access required.", 403);
    if (method == "GET" && path.size() == 2)
        return J(db.query(
            staff ? "SELECT u.id,u.username,u.active,(SELECT avatar FROM user_profiles WHERE user_id=u.id) AS avatar,COALESCE(p.privilege,'teacher') AS privilege FROM users "
                    "u LEFT JOIN staff_access p ON p.user_id=u.id WHERE u.role='teacher' ORDER BY u.username"
                  : "SELECT id,username,active,EXISTS(SELECT 1 FROM face_enrollments WHERE user_id=users.id) AS face_enrolled,(SELECT avatar FROM user_profiles WHERE user_id=users.id) AS avatar FROM users WHERE role='student' ORDER BY username"));
    bool create = method == "POST" && path.size() == 2;
    string target = create ? "" : identifier(path.size() == 3 ? path[2] : "");
    if (method == "DELETE" && !staff) {
        db.query("DELETE FROM users WHERE role='student' AND id=" + target);
        check(db.affected != 0, "Student not found.", 404);
        return ok();
    }
    check(create || method == "PUT");
    string name = userName(body.get("username"));
    string active = create && !staff && !body.contains("active") ? "1" : flag(body.get("active"));
    string priv = s(body.get("privilege"));
    if (staff)
        check(priv == "admin" || priv == "teacher" || priv == "viewer", "Invalid privilege.");
    string hash;
    if (create || !s(body.get("password")).empty()) {
        check(body.get("password").is<string>());
        hash = sql(passwordHash(s(body.get("password"))));
    }
    Transaction tx(db);
    if (staff) {
        check(!missing(db.one("SELECT user_id FROM staff_access WHERE privilege='admin' AND user_id=" + uid +
                              " FOR UPDATE")),
              "Administrator required.", 403);
        check(target != uid || (active == "1" && priv == "admin"),
              "Keep your own administrator account active.", 409);
    }
    check(create || hash.empty() || (role == "admin" && target != uid), "Use My profile or ask an administrator.", 403);
    if (create) {
        db.query("INSERT INTO users(username,password_hash,role,active) VALUES(" + sql(name) + "," + hash +
                 "," + kind + "," + active + ")");
        target = dec(db.last);
    } else {
        db.query("UPDATE users SET username=" + sql(name) + ",active=" + active +
                 (hash.empty() ? "" : ",password_hash=" + hash) + " WHERE id=" + target +
                 " AND role=" + kind);
        check(db.affected != 0, "Account not found.", 404);
        db.query("DELETE FROM sessions WHERE user_id=" + target);
    }
    if (!staff && body.contains("face_photo")) enrollFace(db, target, body.get("face_photo"));
    if (body.contains("avatar"))
        saveAvatar(db, target, body.get("avatar"));
    if (staff)
        db.query("INSERT INTO staff_access VALUES(" + target + "," + sql(priv) +
                 ") ON DUPLICATE KEY UPDATE privilege=VALUES(privilege)");
    tx.commit();
    return staff || create ? created(atoi(target.c_str())) : ok();
}
} // namespace ep
