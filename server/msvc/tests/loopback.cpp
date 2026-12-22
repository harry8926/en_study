// Test transport for non-Windows CI. Uses cpp-httplib 0.18.3 only in this test file.
#include "httplib.h"
#include "../src/server.h"
int main(int argc, char **argv) {
    using namespace ep;
    try {
        loadConfig("../server.conf");
        startLog("..");
        startLibraries();
        if (argc == 2 && string(argv[1]) == "--init") {
            initialize("..");
            logEvent(Info, "Database initialized");
            return 0;
        }
        httplib::Server server;
        auto handle = [](const httplib::Request &r, httplib::Response &out) {
            Request req;
            req.method = r.method;
            req.path = r.path;
            req.auth = r.get_header_value("Authorization");
            req.contentType = r.get_header_value("Content-Type");
            req.peer = r.remote_addr;
            req.realIp = r.get_header_value("X-Real-IP");
            req.body = r.body;
            Response response = serve("..", req);
            out.status = response.status;
            out.set_content(response.body, response.mime);
            if (!response.filename.empty())
                out.set_header("Content-Disposition", "attachment; filename=" + response.filename);
        };
        server.Get("/.*", handle);
        server.Post("/.*", handle);
        server.Put("/.*", handle);
        server.Patch("/.*", handle);
        server.Delete("/.*", handle);
        thread([]() {
            for (;;) {
                try {
                    sweep();
                } catch (const exception &e) {
                    cerr << e.what() << endl;
                }
                this_thread::sleep_for(chrono::seconds(1));
            }
        }).detach();
        logEvent(Info, "Server starting");
        return server.listen("127.0.0.1", atoi(env("PORT", "19876").c_str())) ? 0 : 1;
    } catch (const exception &e) {
        logEvent(Fatal, "Server startup failed");
        cerr << e.what() << endl;
        return 1;
    }
}
