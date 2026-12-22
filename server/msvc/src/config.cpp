#include "server.h"
#include <cerrno>

namespace ep {
// Read once before the request workers start. Only declared settings are accepted.
static map<string, string> settings;

static string trim(const string &value) {
    size_t start = value.find_first_not_of(" \t");
    if (start == string::npos)
        return "";
    return value.substr(start, value.find_last_not_of(" \t") - start + 1);
}

void loadConfig(const string &file) {
    const char *names[] = {"DB_HOST", "DB_PORT", "DB_NAME", "DB_USER", "DB_PASSWORD", "DB_SOCKET",
                           "LOG_LEVEL", "LOG_FILE", "LOG_PROXY_IP"};
    const size_t count = sizeof(names) / sizeof(names[0]);
    set<string> allowed(names, names + count);
    map<string, string> values;
    errno = 0;
    ifstream input(file.c_str(), ios::binary);
    if (!input.is_open() && errno != ENOENT)
        throw runtime_error("Cannot read server.conf.");
    string line;
    int number = 0;
    while (getline(input, line)) {
        ++number;
        if (number == 1 && line.compare(0, 3, "\xef\xbb\xbf") == 0)
            line.erase(0, 3);
        if (!line.empty() && line[line.size() - 1] == '\r')
            line.resize(line.size() - 1);
        string clean = trim(line);
        if (clean.empty() || clean[0] == '#')
            continue;
        size_t eq = line.find('=');
        string key = trim(line.substr(0, eq));
        if (eq == string::npos || !allowed.count(key) || values.count(key) || line.find('\0') != string::npos)
            throw runtime_error("Invalid or duplicate setting in server.conf at line " + dec(number));
        // Preserve spaces and additional '=' or '#' characters in passwords.
        values[key] = key == "DB_PASSWORD" ? line.substr(eq + 1) : trim(line.substr(eq + 1));
    }
    if (input.bad())
        throw runtime_error("Cannot read server.conf.");
    for (size_t i = 0; i < count; ++i) {
        const string key = names[i];
        if (getenv(names[i]) != NULL)
            values[key] = env(names[i]);
        if (values.count(key) && values[key].empty() && key != "DB_PASSWORD" && key != "DB_SOCKET")
            throw runtime_error("Empty " + key + ".");
    }
    const string port = values.count("DB_PORT") ? values["DB_PORT"] : "3306";
    if (port.size() > 5 || port[0] == '0' || port.find_first_not_of("0123456789") != string::npos ||
        atoi(port.c_str()) > 65535)
        throw runtime_error("Invalid DB_PORT.");
    settings.swap(values);
}

string dbSetting(const string &key, const string &fallback) {
    map<string, string>::const_iterator value = settings.find(key);
    return value == settings.end() ? fallback : value->second;
}
} // namespace ep
