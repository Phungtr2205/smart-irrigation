// PC simulator: runs the same controller as the Arduino against a simple soil model.
#include <iostream>
#include <string>

#include "firmware/irrigation.hpp"

int main(int argc, char* argv[]) {
    std::string scenario = argc > 1 ? argv[1] : "normal";
    if (argc > 2 || (scenario != "normal" && scenario != "empty-tank")) {
        std::cerr << "Usage: simulator [normal|empty-tank]\n";
        return 1;
    }

    IrrigationController controller;
    int moisture = 36;

    for (int second = 0; second <= 60; second++) {
        int raw = RAW_DRY - moisture * (RAW_DRY - RAW_WET) / 100;
        controller.update(raw, second * 1000);

        if (second % 3 == 0) {
            std::string bar(moisture / 4, '#');
            bar.resize(25, '.');
            std::cout << (second < 10 ? " " : "") << second << "s  [" << bar << "] "
                      << (moisture < 10 ? " " : "") << moisture << "%  "
                      << stateName(controller.state()) << '\n';
        }

        if (controller.pumpOn() && scenario == "normal") {
            moisture += 4;
        } else if (moisture > 0) {
            moisture -= 1;
        }
    }
}
