#include "server.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <http.h>
#include <process.h>
#include <mysql.h>

namespace ep {
static HANDLE stopEvent, queueHandle;
static BOOL WINAPI stop(DWORD reason) {
    if (reason != CTRL_C_EVENT && reason != CTRL_BREAK_EVENT)
        return FALSE;
    SetEvent(stopEvent);
    return TRUE;
}
static void validate(ULONG code, const char *operation) {
    if (code == NO_ERROR)
        return;
    cerr << operation << " failed (" << code << ")" << endl;
    if (code == ERROR_ACCESS_DENIED)
        cerr << "Reserve the URL for this account as described in README.md." << endl;
    throw runtime_error("HTTP Server API initialization failed.");
}
static string header(const HTTP_REQUEST &req, HTTP_HEADER_ID id) {
    const HTTP_KNOWN_HEADER &h = req.Headers.KnownHeaders[id];
    return h.pRawValue ? string(h.pRawValue, h.RawValueLength) : "";
}
static string method(const HTTP_REQUEST &req) {
    switch (req.Verb) {
    case HttpVerbGET:
        return "GET";
    case HttpVerbPOST:
        return "POST";
    case HttpVerbPUT:
        return "PUT";
    case HttpVerbDELETE:
        return "DELETE";
    case HttpVerbUnknown:
        return string(req.pUnknownVerb, req.UnknownVerbLength);
    default:
        return "";
    }
}
static Response handle(const HTTP_REQUEST &req) {
    const SOCKADDR *peer = req.Address.pRemoteAddress;
    if (!peer || peer->sa_family != AF_INET || ((const SOCKADDR_IN *)peer)->sin_addr.S_un.S_un_b.s_b1 != 127)
        return failure(403, "A local connection is required.");
    Request input;
    input.method = method(req);
    input.path.assign(req.pRawUrl, req.RawUrlLength);
    input.path = input.path.substr(0, input.path.find('?'));
    input.auth = header(req, HttpHeaderAuthorization);
    input.contentType = header(req, HttpHeaderContentType);
    char address[INET_ADDRSTRLEN] = {};
    InetNtopA(AF_INET, (void *)&((const SOCKADDR_IN *)peer)->sin_addr, address, sizeof address);
    input.peer = address;
    for (USHORT i = 0; i < req.Headers.UnknownHeaderCount; ++i) {
        const HTTP_UNKNOWN_HEADER &h = req.Headers.pUnknownHeaders[i];
        if (h.NameLength == 9 && _strnicmp(h.pName, "X-Real-IP", 9) == 0 && h.RawValueLength)
            input.realIp.assign(h.pRawValue, h.RawValueLength);
    }
    if (req.Flags & HTTP_REQUEST_FLAG_MORE_ENTITY_BODY_EXISTS) {
        char block[8192];
        for (;;) {
            ULONG count = 0;
            ULONG result = HttpReceiveRequestEntityBody(queueHandle, req.RequestId, 0, block, sizeof block,
                                                        &count, NULL);
            if (result == ERROR_HANDLE_EOF)
                break;
            if (result != NO_ERROR || !count)
                return logged(input, failure(400, "Incomplete request."));
            if (input.body.size() + count > 65536)
                return logged(input, failure(413, "Request too large."));
            input.body.append(block, count);
        }
    }
    return serve(".", input);
}
static void known(HTTP_RESPONSE &response, HTTP_HEADER_ID key, const string &v) {
    HTTP_KNOWN_HEADER &h = response.Headers.KnownHeaders[key];
    h.pRawValue = v.c_str();
    h.RawValueLength = USHORT(v.size());
}
static void extra(HTTP_UNKNOWN_HEADER &h, const char *name, const char *value) {
    h.pName = name;
    h.NameLength = USHORT(strlen(name));
    h.pRawValue = value;
    h.RawValueLength = USHORT(strlen(value));
}
static void sendReply(HTTP_REQUEST_ID id, Response &reply) {
    HTTP_RESPONSE response;
    ZeroMemory(&response, sizeof(response));
    response.StatusCode = USHORT(reply.status);
    response.pReason = reply.status == 200 ? "OK" : "Error";
    response.ReasonLength = USHORT(strlen(response.pReason));
    string length = dec(int(reply.body.size())), cache = "no-store",
           attachment = "attachment; filename=" + reply.filename;
    known(response, HttpHeaderContentType, reply.mime);
    known(response, HttpHeaderContentLength, length);
    known(response, HttpHeaderCacheControl, cache);
    HTTP_UNKNOWN_HEADER items[3] = {};
    extra(items[0], "X-Content-Type-Options", "nosniff");
    extra(items[1], "Content-Security-Policy", "default-src 'self'; img-src 'self' data:; frame-ancestors 'none'; base-uri 'none'");
    extra(items[2], "Content-Disposition", attachment.c_str());
    response.Headers.pUnknownHeaders = items;
    response.Headers.UnknownHeaderCount = reply.filename.empty() ? 2 : 3;
    HTTP_DATA_CHUNK chunk = {};
    chunk.DataChunkType = HttpDataChunkFromMemory;
    chunk.FromMemory.pBuffer = (void *)reply.body.data();
    chunk.FromMemory.BufferLength = ULONG(reply.body.size());
    response.EntityChunkCount = 1;
    response.pEntityChunks = &chunk;
    HttpSendHttpResponse(queueHandle, id, reply.status == 413 ? HTTP_SEND_RESPONSE_FLAG_DISCONNECT : 0,
                         &response, NULL, NULL, NULL, 0, NULL, NULL);
}
static unsigned __stdcall worker(void *) {
    if (mysql_thread_init() != 0)
        return 1;
    vector<unsigned char> buffer(65536);
    while (WaitForSingleObject(stopEvent, 0) == WAIT_TIMEOUT) {
        HTTP_REQUEST *r = (HTTP_REQUEST *)&buffer[0];
        ULONG bytes = 0;
        ULONG code =
            HttpReceiveHttpRequest(queueHandle, HTTP_NULL_ID, 0, r, ULONG(buffer.size()), &bytes, NULL);
        if (code == ERROR_MORE_DATA) {
            HttpCancelHttpRequest(queueHandle, r->RequestId, NULL);
            continue;
        }
        if (code != NO_ERROR) {
            if (code == ERROR_OPERATION_ABORTED)
                break;
            continue;
        }
        try {
            Response response = handle(*r);
            sendReply(r->RequestId, response);
        } catch (...) {
            Response err = failure(500, "Server error.");
            sendReply(r->RequestId, err);
        }
    }
    mysql_thread_end();
    return 0;
}
static void run() {
    string port = identifier(env("PORT", "18764"));
    check(atoi(port.c_str()) <= 65535, "Invalid port.");
    string url = "http://127.0.0.1:" + port + "/";
    HTTPAPI_VERSION version = {2, 0};
    HTTP_SERVER_SESSION_ID session = 0;
    HTTP_URL_GROUP_ID group = 0;
    validate(HttpInitialize(version, HTTP_INITIALIZE_SERVER, NULL), "HttpInitialize");
    validate(HttpCreateServerSession(version, &session, 0), "HttpCreateServerSession");
    validate(HttpCreateUrlGroup(session, &group, 0), "HttpCreateUrlGroup");
    validate(HttpCreateRequestQueue(version, NULL, NULL, 0, &queueHandle), "HttpCreateRequestQueue");
    HTTP_BINDING_INFO binding = {};
    binding.Flags.Present = 1;
    binding.RequestQueueHandle = queueHandle;
    validate(HttpSetUrlGroupProperty(group, HttpServerBindingProperty, &binding, sizeof binding),
             "Bind request queue");
    validate(HttpAddUrlToUrlGroup(group, wstring(url.begin(), url.end()).c_str(), 0, 0), "Register URL");
    stopEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    check(stopEvent != NULL, "Cannot create stop event.");
    SetConsoleCtrlHandler(stop, TRUE);
    HANDLE threads[4];
    for (int i = 0; i < 4; i++) {
        threads[i] = (HANDLE)_beginthreadex(NULL, 0, worker, NULL, 0, NULL);
        check(threads[i] != NULL, "Cannot start HTTP worker.");
    }
    logEvent(Info, "Server started on port " + port);
    cout << "EnglishServer on " << url << "  (Ctrl+C to stop)" << endl;
    do {
        try {
            sweep();
        } catch (const exception &e) {
            logEvent(ErrorLevel, "Deadline check failed");
            cerr << "Deadline check: " << e.what() << endl;
        }
    } while (WaitForSingleObject(stopEvent, 1000) == WAIT_TIMEOUT);
    logEvent(Info, "Server stopping");
    HttpCloseUrlGroup(group);
    HttpShutdownRequestQueue(queueHandle);
    WaitForMultipleObjects(4, threads, TRUE, INFINITE);
    for (int i = 0; i < 4; i++)
        CloseHandle(threads[i]);
    SetConsoleCtrlHandler(stop, FALSE);
    CloseHandle(stopEvent);
    HttpCloseRequestQueue(queueHandle);
    HttpCloseServerSession(session);
    HttpTerminate(HTTP_INITIALIZE_SERVER, NULL);
}
} // namespace ep
int main(int argc, char **argv) {
    using namespace ep;
    try {
        wchar_t path[MAX_PATH] = {};
        DWORD length = GetModuleFileNameW(NULL, path, MAX_PATH);
        check(length > 0 && length < MAX_PATH, "Executable path is too long.");
        wstring folder(path);
        check(SetCurrentDirectoryW(folder.substr(0, folder.find_last_of(L"\\")).c_str()) != 0,
              "Cannot open server folder.");
        loadConfig("server.conf");
        startLog(".");
        startLibraries();
        if (argc == 2 && string(argv[1]) == "--init") {
            initialize(".");
            logEvent(Info, "Database initialized");
            cout << "Database ready." << endl;
            return 0;
        }
        check(argc == 1, "Usage: EnglishServer.exe [--init]");
        readFile("./frontend/index.html");
        {
            DB db;
            db.query("SELECT user_id FROM staff_access LIMIT 0");
        }
        run();
        return 0;
    } catch (const exception &e) {
        logEvent(Fatal, argc == 2 ? "Database initialization failed" : "Server startup failed");
        cerr << e.what() << endl;
        return 1;
    }
}
