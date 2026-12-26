#undef NDEBUG
#include <cassert>
#include <iostream>

#include "../firmware/irrigation.hpp"

const int DRY = 570;     // 10%
const int MIDDLE = 450;  // 50%
const int WET = 390;     // 70%

int main() {
    assert(moisturePercent(RAW_DRY) == 0);
    assert(moisturePercent(RAW_WET) == 100);
    assert(moisturePercent(899) == 0);
    assert(moisturePercent(101) == 100);

    // Starts when dry, keeps going through the middle, stops when wet.
    IrrigationController normal;
    normal.update(MIDDLE, 0);
    assert(!normal.pumpOn());
    normal.update(DRY, 1000);
    assert(normal.pumpOn());
    normal.update(MIDDLE, 2000);
    assert(normal.pumpOn());
    normal.update(WET, 3000);
    assert(normal.state() == State::Idle);

    // Pumping too long is a fault, and the fault stays.
    IrrigationController emptyTank;
    emptyTank.update(DRY, 0);
    emptyTank.update(DRY, MAX_WATERING_MS - 1);
    assert(emptyTank.pumpOn());
    emptyTank.update(DRY, MAX_WATERING_MS);
    assert(emptyTank.state() == State::Fault);
    emptyTank.update(DRY, MAX_WATERING_MS + 1000);
    assert(!emptyTank.pumpOn());

    // A bad reading while watering stops the pump.
    for (int badRaw : {0, 1023}) {
        IrrigationController broken;
        broken.update(DRY, 0);
        broken.update(badRaw, 1000);
        assert(broken.state() == State::Fault);
    }

    // The timeout still works when millis() wraps to 0 after about 49 days.
    IrrigationController wrap;
    uint32_t start = UINT32_MAX - 4999;
    wrap.update(DRY, start);
    wrap.update(DRY, start + 10000);
    assert(wrap.pumpOn());
    wrap.update(DRY, start + MAX_WATERING_MS);
    assert(wrap.state() == State::Fault);

    std::cout << "All tests passed\n";
}
