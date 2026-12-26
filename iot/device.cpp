// Virtual device: runs the same controller as the Arduino in real time and reports to the server.
#include "third_party/httplib.h"

#include <chrono>
#include <iostream>
#include <string>
#include <thread>

#include "../firmware/irrigation.hpp"
#include "config.hpp"

int main(int argc, char* argv[]) {
    std::string scenario = argc > 1 ? argv[1] : "normal";
    if (argc > 2 || (scenario != "normal" && scenario != "empty-tank")) {
        std::cerr << "Usage: device [normal|empty-tank]\n";
        return 1;
    }

    httplib::Client client(SERVER_HOST, SERVER_PORT);
    client.set_connection_timeout(0, 300000);  // 0.3 s, so a dead server cannot hold up the pump control
    client.set_read_timeout(0, 300000);
    client.set_write_timeout(0, 300000);
    const httplib::Headers headers = {{"X-Device-Key", deviceKey()}};

    IrrigationController controller;
    int moisture = 36;
    const auto start = std::chrono::steady_clock::now();

    for (int second = 0;; second++) {
        std::this_thread::sleep_until(start + std::chrono::seconds(second));

        // Control first, network second: the plant is safe even when the server is down.
        int raw = RAW_DRY - moisture * (RAW_DRY - RAW_WET) / 100;
        controller.update(raw, (uint32_t)second * 1000);

        const httplib::Params reading = {{"raw", std::to_string(raw)},
                                         {"moisture", std::to_string(moisturePercent(raw))},
                                         {"state", stateName(controller.state())}};
        auto res = client.Post("/api/readings", headers, reading);
        std::string sent = !res ? "server offline" : res->status == 204 ? "sent"
                                                   : "rejected, HTTP " + std::to_string(res->status);
        std::cout << second << "s  " << moisture << "%  " << stateName(controller.state()) << "  ("
                  << sent << ")" << std::endl;

        if (controller.pumpOn() && scenario == "normal") {
            moisture += 4;
        } else if (moisture > 0) {
            moisture -= 1;
        }
    }
}
