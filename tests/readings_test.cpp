#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <iostream>

#include "../iot/readings.hpp"

int main() {
    // Valid readings, including a broken sensor that the dashboard must be able to show.
    auto ok = parseReading(5, "450", "50", "WATERING");
    assert(ok && ok->raw == 450 && ok->moisture == 50 && ok->state == State::Watering);
    assert(parseReading(5, "0", "100", "FAULT"));

    // Bad input is refused.
    assert(!parseReading(5, "", "50", "IDLE"));
    assert(!parseReading(5, "450x", "50", "IDLE"));
    assert(!parseReading(5, "-1", "50", "IDLE"));
    assert(!parseReading(5, "4096", "50", "IDLE"));
    assert(!parseReading(5, "99999999999", "50", "IDLE"));
    assert(!parseReading(5, "450", "101", "IDLE"));
    assert(!parseReading(5, "450", "50", "idle"));
    assert(!parseReading(5, "450", "50", "IDLE\",\"x\":\""));

    // Readings survive a restart, and a damaged line is skipped.
    const char* path = "readings_test.csv";
    std::remove(path);
    {
        ReadingLog log(path);
        assert(log.add({1000, 450, 50, State::Idle}));
    }
    std::ofstream(path, std::ios::app) << "2000,45\n";
    {
        ReadingLog log(path);
        assert(log.add({3000, 510, 30, State::Fault}));
    }
    {
        ReadingLog log(path);
        assert(log.recent().size() == 2);
        assert(log.json(9) ==
               "{\"now\":9,\"startBelow\":30,\"stopAt\":60,\"readings\":["
               "{\"time\":1000,\"raw\":450,\"moisture\":50,\"state\":\"IDLE\"},"
               "{\"time\":3000,\"raw\":510,\"moisture\":30,\"state\":\"FAULT\"}]}");

        // Memory stays bounded.
        for (size_t i = 0; i < ReadingLog::KEEP + 10; i++) log.add({4000, 450, 50, State::Idle});
        assert(log.recent().size() == ReadingLog::KEEP);
    }
    std::remove(path);

    std::cout << "All readings tests passed\n";
}
