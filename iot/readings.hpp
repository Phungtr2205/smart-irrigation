#pragma once
#include <charconv>
#include <cstdint>
#include <deque>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>

#include "../firmware/irrigation.hpp"

struct Reading {
    int64_t timeMs;  // server clock, milliseconds since 1970
    int raw;
    int moisture;
    State state;
};

template <typename T>
std::optional<T> parseNumber(const std::string& text, T min, T max) {
    T value{};
    const char* end = text.data() + text.size();
    auto [stop, error] = std::from_chars(text.data(), end, value);
    if (error != std::errc() || stop != end || value < min || value > max) return std::nullopt;
    return value;
}

// Everything from the network or the file goes through here. Returns nothing if any field is invalid.
inline std::optional<Reading> parseReading(int64_t timeMs, const std::string& raw,
                                           const std::string& moisture, const std::string& state) {
    auto rawValue = parseNumber(raw, 0, 4095);  // Arduino Uno gives up to 1023, ESP32 up to 4095
    auto moistureValue = parseNumber(moisture, 0, 100);
    if (!rawValue || !moistureValue) return std::nullopt;
    for (State s : {State::Idle, State::Watering, State::Fault}) {
        if (state == stateName(s)) return Reading{timeMs, *rawValue, *moistureValue, s};
    }
    return std::nullopt;
}

// Keeps recent readings in memory and appends all of them to a CSV file.
// shortcut: the file grows by about 3 MB a day per device, switch to SQLite when you need queries or cleanup.
class ReadingLog {
public:
    static constexpr size_t KEEP = 300;  // 5 minutes at one reading per second

    explicit ReadingLog(const std::string& path) {
        std::ifstream in(path);
        std::string line;
        while (std::getline(in, line)) {
            std::istringstream fields(line);
            std::string time, raw, moisture, state;
            std::getline(fields, time, ',');
            std::getline(fields, raw, ',');
            std::getline(fields, moisture, ',');
            std::getline(fields, state);
            auto timeMs = parseNumber<int64_t>(time, 0, INT64_MAX);
            if (!timeMs) continue;  // a line cut short by a crash must not stop the server
            if (auto reading = parseReading(*timeMs, raw, moisture, state)) remember(*reading);
        }
        in.close();
        file_.open(path, std::ios::app);
        if (!file_) throw std::runtime_error("cannot write to " + path);
    }

    // Returns false if the reading could not be saved.
    bool add(const Reading& r) {
        file_.clear();  // try again after an earlier failure, such as a full disk
        file_ << r.timeMs << ',' << r.raw << ',' << r.moisture << ',' << stateName(r.state) << std::endl;
        if (!file_) return false;
        remember(r);
        return true;
    }

    const std::deque<Reading>& recent() const { return recent_; }

    std::string json(int64_t nowMs) const {
        std::ostringstream out;
        out << "{\"now\":" << nowMs << ",\"startBelow\":" << START_BELOW_PERCENT
            << ",\"stopAt\":" << STOP_AT_PERCENT << ",\"readings\":[";
        const char* comma = "";
        for (const Reading& r : recent_) {
            out << comma << "{\"time\":" << r.timeMs << ",\"raw\":" << r.raw
                << ",\"moisture\":" << r.moisture << ",\"state\":\"" << stateName(r.state) << "\"}";
            comma = ",";
        }
        out << "]}";
        return out.str();
    }

private:
    void remember(const Reading& r) {
        recent_.push_back(r);
        if (recent_.size() > KEEP) recent_.pop_front();
    }

    std::deque<Reading> recent_;
    std::ofstream file_;
};
