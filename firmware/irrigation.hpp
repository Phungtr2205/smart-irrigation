#pragma once
#include <stdint.h>

// Calibrate for your sensor: read it in dry air, then in a glass of water.
const int RAW_DRY = 600;
const int RAW_WET = 300;

// Readings outside this range mean a short circuit or a broken sensor.
// shortcut: an unplugged sensor can still float inside this range, add a pull-up resistor to catch it.
const int RAW_MIN_VALID = 100;
const int RAW_MAX_VALID = 900;

const int START_BELOW_PERCENT = 30;
const int STOP_AT_PERCENT = 60;
const uint32_t MAX_WATERING_MS = 20000;

inline int moisturePercent(int raw) {
    long percent = (long)(RAW_DRY - raw) * 100 / (RAW_DRY - RAW_WET);
    if (percent < 0) return 0;
    if (percent > 100) return 100;
    return (int)percent;
}

enum class State { Idle, Watering, Fault };

inline const char* stateName(State state) {
    switch (state) {
        case State::Idle: return "IDLE";
        case State::Watering: return "WATERING";
        default: return "FAULT";
    }
}

// Decides when the pump runs. Knows nothing about pins, so it also runs on a PC.
class IrrigationController {
public:
    void update(int raw, uint32_t nowMs) {
        if (state_ == State::Fault) return;  // stays off until the board is reset

        if (raw < RAW_MIN_VALID || raw > RAW_MAX_VALID) {
            state_ = State::Fault;
            return;
        }

        int moisture = moisturePercent(raw);
        if (state_ == State::Idle && moisture < START_BELOW_PERCENT) {
            state_ = State::Watering;
            wateringSince_ = nowMs;
        } else if (state_ == State::Watering) {
            if (moisture >= STOP_AT_PERCENT) {
                state_ = State::Idle;
            } else if (nowMs - wateringSince_ >= MAX_WATERING_MS) {
                state_ = State::Fault;  // empty tank, broken pump or leaking pipe
            }
        }
    }

    State state() const { return state_; }
    bool pumpOn() const { return state_ == State::Watering; }

private:
    State state_ = State::Idle;
    uint32_t wateringSince_ = 0;
};
