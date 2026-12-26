// Receives readings from the device, stores them and shows the dashboard.
#include "third_party/httplib.h"

#include <chrono>
#include <iostream>
#include <mutex>

#include "config.hpp"
#include "readings.hpp"

int64_t nowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

int main() try {
    const std::string key = deviceKey();
    ReadingLog log("readings.csv");
    std::mutex logMutex;  // requests are handled on several threads

    httplib::Server server;
    server.set_payload_max_length(1024);
    // The library's default lets two servers share the port, which would split the readings between them.
    server.set_socket_options([](socket_t sock) {
#ifdef _WIN32
        httplib::set_socket_opt(sock, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, 1);
#else
        httplib::set_socket_opt(sock, SOL_SOCKET, SO_REUSEADDR, 1);
#endif
    });

    server.Post("/api/readings", [&](const httplib::Request& req, httplib::Response& res) {
        if (req.get_header_value("X-Device-Key") != key) {
            res.status = 401;
            return;
        }
        std::lock_guard<std::mutex> lock(logMutex);
        auto reading = parseReading(nowMs(), req.get_param_value("raw"),
                                    req.get_param_value("moisture"), req.get_param_value("state"));
        if (!reading) {
            res.status = 400;
            return;
        }
        res.status = log.add(*reading) ? 204 : 500;
    });

    server.Get("/api/readings", [&](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> lock(logMutex);
        res.set_content(log.json(nowMs()), "application/json");
    });

    server.Get("/", [](const httplib::Request&, httplib::Response& res) {
        res.set_file_content("iot/dashboard.html", "text/html; charset=utf-8");
    });

    if (!std::ifstream("iot/dashboard.html")) {
        std::cerr << "Run the server from the project folder: iot/dashboard.html not found\n";
        return 1;
    }
    if (!server.bind_to_port(SERVER_HOST, SERVER_PORT)) {
        std::cerr << "Port " << SERVER_PORT << " is already in use\n";
        return 1;
    }
    std::cout << "Dashboard: http://localhost:" << SERVER_PORT << "  (Ctrl+C to stop)" << std::endl;
    server.listen_after_bind();
} catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << '\n';
    return 1;
}
