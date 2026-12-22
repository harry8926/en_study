#include "server.h"
#include <cerrno>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <direct.h>
#else
#include <arpa/inet.h>
#include <mutex>
#include <sys/stat.h>
#endif

namespace ep {
namespace {
const char *levels[] = {"debug", "info", "error", "fatal"};
int threshold = Info;
string destination;
bool proxy = false;
#ifdef _WIN32
SRWLOCK writer = SRWLOCK_INIT;
struct Lock {
    Lock() { AcquireSRWLockExclusive(&writer); }
    ~Lock() { ReleaseSRWLockExclusive(&writer); }
};
#else
std::mutex writer;
struct Lock {
    std::lock_guard<std::mutex> guard;
    Lock() : guard(writer) {}
};
#endif
string timestamp() {
    time_t now = time(NULL);
    tm utc;
#ifdef _WIN32
    gmtime_s(&utc, &now);
#else
    gmtime_r(&now, &utc);
#endif
    char value[32];
    strftime(value, sizeof value, "%Y-%m-%dT%H:%M:%SZ", &utc);
    return value;
}
bool isAddress(const string &value) {
    unsigned char address[16];
#ifdef _WIN32
    return InetPtonA(AF_INET, value.c_str(), address) == 1 ||
           InetPtonA(AF_INET6, value.c_str(), address) == 1;
#else
    return inet_pton(AF_INET, value.c_str(), address) == 1 ||
           inet_pton(AF_INET6, value.c_str(), address) == 1;
#endif
}
// Discard unrecognized path segments, including any credentials sent to a wrong URL.
string target(const string &path) {
    if (path.compare(0, 5, "/api/") != 0)
        return "dashboard";
    const string allowed = "|login|session|materials|tests|admin|attempts|enter|status|answers|result|clock|incidents|face|"
                           "users|staff|monitor|logs|reports|csv|xlsx|";
    istringstream parts(path.substr(5));
    string part;
    if (path.size() > 96)
        return "unknown API";
    while (getline(parts, part, '/')) {
        if (part.empty() || part.find('|') != string::npos ||
            (allowed.find("|" + part + "|") == string::npos &&
             (part.size() > 10 || part.find_first_not_of("0123456789") != string::npos)))
            return "unknown API";
    }
    return path;
}
} // namespace

void startLog(const string &root) {
    string level = dbSetting("LOG_LEVEL", "info");
    for (size_t i = 0; i < level.size(); ++i)
        level[i] = (char)tolower((unsigned char)level[i]);
    threshold = 0;
    while (threshold < 4 && level != levels[threshold])
        ++threshold;
    check(threshold < 4, "Invalid LOG_LEVEL.");
    string file = dbSetting("LOG_FILE", "server.log");
    check(file.size() >= 5 && file.size() <= 64 && file.substr(file.size() - 4) == ".log" &&
              file.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") ==
                  file.size() - 4, "Invalid LOG_FILE.");
    string setting = dbSetting("LOG_PROXY_IP", "0");
    check(setting == "0" || setting == "1", "Invalid LOG_PROXY_IP.");
    proxy = setting == "1";
    string dir = root + "/logs";
#ifdef _WIN32
    int result = _mkdir(dir.c_str());
#else
    int result = mkdir(dir.c_str(), 0700);
#endif
    check(result == 0 || errno == EEXIST, "Cannot create logs directory.");
    string path = dir + "/" + file;
    ofstream test(path.c_str(), ios::app);
    check(test.good(), "Cannot open log file.");
    destination = path;
}

void logEvent(Level level, const string &what, const string &who, const string &ip) {
    if (level < threshold || destination.empty())
        return;
    Lock lock;
    const string line = "{\"time\":\"" + timestamp() + "\",\"level\":\"" + levels[level] +
                        "\",\"who\":" + str(who).serialize() + ",\"what\":" + str(what).serialize() +
                        ",\"ip\":" + str(ip).serialize() + "}";
    ofstream output(destination.c_str(), ios::app);
    output << line << endl;
    if (!output)
        cerr << line << endl;
}

Response logged(const Request &req, const Response &response) {
    string ip = req.peer;
    if (proxy && (ip == "127.0.0.1" || ip == "::1" || ip == "::ffff:127.0.0.1") &&
        isAddress(req.realIp))
        ip = req.realIp;
    string method = req.method;
    if (method != "GET" && method != "POST" && method != "PUT" && method != "PATCH" &&
        method != "DELETE" && method != "HEAD")
        method = "OTHER";
    string path = target(req.path);
    bool read = (method == "GET" || method == "HEAD") && path.find("/csv") == string::npos &&
                path.find("/xlsx") == string::npos;
    Level level = response.status >= 400 ? ErrorLevel : read ? Debug : Info;
    string action = response.status < 400 ? req.action : "";
    if (path.find("/incidents") != string::npos && action.find(" left ") != 0 &&
        action.find(" connection_restored ") != 0) level = ErrorLevel;
    logEvent(level, method + " " + path + action + " " + dec(response.status),
             req.actor.empty() ? "anonymous" : req.actor, ip);
    return response;
}
} // namespace ep
