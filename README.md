# Smart Irrigation

An Arduino controller that waters a plant when the soil gets dry, and shuts the pump off when something goes wrong. The control logic is plain C++, so you can also run it on a PC without any hardware.

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> WATERING: moisture below 30%
    WATERING --> IDLE: moisture reaches 60%
    WATERING --> FAULT: pump on for 20 s
    IDLE --> FAULT: bad sensor reading
    WATERING --> FAULT: bad sensor reading
```

In `FAULT` the pump stays off and the built-in LED stays on until you reset the board. This protects the pump from running dry and the room from flooding.

## Try it on a PC

You need a C++ compiler such as `g++`.

```sh
g++ main.cpp -o simulator
./simulator              # normal watering
./simulator empty-tank   # the pump runs but no water comes
```

In PowerShell, use `.\simulator` instead of `./simulator`.

Part of the normal run:

```text
 6s  [#######..................] 30%  IDLE
 9s  [#########................] 37%  WATERING
12s  [############.............] 49%  WATERING
15s  [###############..........] 61%  IDLE
```

The simulated soil dries and fills much faster than real soil.

## Build the hardware

> **Status:** tested in the simulator only, not yet on a real board.

Parts: Arduino Uno, analog soil moisture sensor, relay module, 5 V pump and a separate 5 V supply for the pump.

| From              | To                              |
|-------------------|---------------------------------|
| Sensor VCC, GND   | Arduino 5V, GND                 |
| Sensor AOUT       | Arduino A0                      |
| Relay VCC, GND    | Arduino 5V, GND                 |
| Relay IN          | Arduino D7                      |
| Pump supply +     | Relay COM                       |
| Relay NO          | Pump +                          |
| Pump supply -     | Pump -                          |

Do not power the pump from an Arduino pin. Keep the electronics away from the water.

1. Open `firmware/firmware.ino` in the Arduino IDE and upload it with the pump supply disconnected.
2. Open the Serial Monitor at 9600 baud. Note the `raw` value with the sensor in dry air, then in water.
3. Put those values in `RAW_DRY` and `RAW_WET` in `firmware/irrigation.hpp`.
4. Check that the relay is off in `IDLE`. If it is on, swap `RELAY_ON` and `RELAY_OFF` in `firmware.ino`.
5. Upload again, then connect the pump supply.

## Code

- [`firmware/irrigation.hpp`](firmware/irrigation.hpp): the control logic and its settings
- [`firmware/firmware.ino`](firmware/firmware.ino): Arduino pins and serial output
- [`main.cpp`](main.cpp): the PC simulator
- [`tests/test.cpp`](tests/test.cpp): tests for the control logic

Run the tests:

```sh
g++ tests/test.cpp -o tests/test.exe
./tests/test.exe
```
