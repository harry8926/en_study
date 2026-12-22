#include "server.h"
namespace ep {
// Small uncompressed ZIP writer for the five fixed parts of a single-sheet workbook.
static string le(unsigned value, int bytes = 2) {
    string out;
    while (bytes--) {
        out += char(value & 255);
        value >>= 8;
    }
    return out;
}
static unsigned crc(const string &content) {
    unsigned v = ~0u;
    for (size_t i = 0; i < content.size(); ++i) {
        v ^= (unsigned char)content[i];
        for (int j = 0; j < 8; ++j)
            v = (v >> 1) ^ ((v & 1) ? 0xedb88320u : 0);
    }
    return ~v;
}
struct Zip {
    string data, index;
    int count;
    Zip() : count(0) {}
    void add(const string &name, const string &value) {
        string size = le(unsigned(value.size()), 4);
        string common =
            le(20) + le(0, 6) + le(33) + le(crc(value), 4) + size + size + le(unsigned(name.size())) + le(0);
        index += "PK\001\002" + le(20) + common + le(0, 10) + le(unsigned(data.size()), 4) + name;
        data += "PK\003\004" + common + name + value;
        ++count;
    }
    string finish() {
        return data + index + "PK\005\006" + le(0, 4) + le(count) + le(count) +
               le(unsigned(index.size()), 4) + le(unsigned(data.size()), 4) + le(0);
    }
};
static string escape(const string &v) {
    string out;
    for (size_t i = 0; i < v.size(); ++i) {
        if (v[i] == '&')
            out += "&amp;";
        else if (v[i] == '<')
            out += "&lt;";
        else if (v[i] == '>')
            out += "&gt;";
        else if (v[i] == '_' && i + 6 < v.size() && (v[i + 1] == 'x' || v[i + 1] == 'X') && v[i + 6] == '_')
            out += "_x005F_";
        else
            out += v[i];
    }
    return out;
}
static string quote(const string &value) {
    string out(1, '"');
    size_t p = value.find_first_not_of(" \t\r\n");
    if (p != string::npos && string("=+-@").find(value[p]) != string::npos)
        out += char(39);
    for (size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '"')
            out += '"';
        out += value[i];
    }
    return out + '"';
}
static J utc(const J &t) {
    if (missing(t))
        return J();
    string time = s(t).substr(0, 19);
    time[10] = ' ';
    return str(time);
}
Response download(const J &test, const A &students, const string &format) {
    bool excel = format == "xlsx";
    check(excel || format == "csv");
    const char *headers[] = {"Test ID",    "Class",       "Test",      "State",    "Rank",   "Student",
                             "Attendance", "Start (UTC)", "End (UTC)", "Duration", "Status", "Score / 100"};
    Response out;
    out.filename = "test-" + s(test.get("id")) + "." + format;
    out.mime = excel ? "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet"
                     : "text/csv; charset=utf-8";
    string contents =
        excel ? "<worksheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\"><cols><col "
                "min=\"1\" max=\"12\" width=\"23\" customWidth=\"1\"/></cols><sheetData>"
              : "\xef\xbb\xbf";
    for (size_t i = 0; i <= students.size(); ++i) {
        A cells;
        if (!i) {
            for (int k = 0; k < 12; ++k)
                cells.push_back(str(headers[k]));
        } else {
            const J &r = students[i - 1];
            cells.push_back(test.get("id"));
            cells.push_back(test.get("class_name"));
            cells.push_back(test.get("title"));
            cells.push_back(test.get("state"));
            cells.push_back(r.get("rank"));
            cells.push_back(r.get("student"));
            cells.push_back(r.get("attendance"));
            cells.push_back(utc(r.get("started_at")));
            cells.push_back(utc(r.get("ended_at")));
            cells.push_back(r.get("duration"));
            cells.push_back(r.get("timed_out").get<bool>() ? str("Time expired - submitted")
                                                           : r.get("stage"));
            cells.push_back(r.get("score"));
        }
        if (excel)
            contents += "<row>";
        for (size_t j = 0; j < cells.size(); ++j) {
            string value = s(cells[j]);
            if (excel)
                contents += cells[j].is<double>()
                                ? "<c><v>" + value + "</v></c>"
                                : "<c t=\"inlineStr\"><is><t>" + escape(value) + "</t></is></c>";
            else
                contents += (j ? "," : "") + quote(value);
        }
        contents += excel ? "</row>" : "\r\n";
    }
    if (excel) {
        Zip zip;
#include "workbook.inc"
        zip.add("xl/worksheets/sheet1.xml", contents + "</sheetData><autoFilter ref=\"A1:L" +
                                                dec(int(students.size() + 1)) + "\"/></worksheet>");
        out.body = zip.finish();
    } else
        out.body.swap(contents);
    return out;
}
} // namespace ep
