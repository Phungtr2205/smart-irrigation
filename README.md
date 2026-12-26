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

## Run the IoT version on a PC

No hardware needed. A virtual device runs the same control logic in real time and sends a reading every second to a C++ server, which stores it and shows a live dashboard.

```mermaid
flowchart LR
    D[Virtual device] -->|HTTP, every second| S[C++ server]
    S --> F[(readings.csv)]
    S --> B[Dashboard in the browser]
```

Build in PowerShell, from the project folder:

```powershell
g++ -std=c++17 iot/server.cpp -o server -static -lws2_32
g++ -std=c++17 iot/device.cpp -o device -static -lws2_32
```

On Linux, leave out `-static -lws2_32`.

1. Run `.\server` and open <http://localhost:8080>.
2. In a second terminal, run `.\device` for normal watering, or `.\device empty-tank` to see the fault alert after about 27 seconds.
3. Stop the server while the device runs. The device keeps watering on its own and reconnects when the server is back. Readings taken while the server is down are not stored.

The server only accepts connections from the same PC. The device identifies itself with a key, `dev-key` by default. To change it, set the `IRRIGATION_KEY` environment variable in both terminals.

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
- [`iot/device.cpp`](iot/device.cpp): the virtual device
- [`iot/server.cpp`](iot/server.cpp), [`iot/readings.hpp`](iot/readings.hpp): the server, and how it checks and stores readings
- [`iot/dashboard.html`](iot/dashboard.html): the dashboard
- [`iot/third_party/`](iot/third_party): [cpp-httplib](https://github.com/yhirose/cpp-httplib) 0.72.0, MIT license
- [`tests/test.cpp`](tests/test.cpp): tests for the control logic
- [`tests/readings_test.cpp`](tests/readings_test.cpp): tests for the readings

Run the tests:

```sh
g++ tests/test.cpp -o tests/test.exe
./tests/test.exe
g++ -std=c++17 tests/readings_test.cpp -o tests/readings_test.exe -static
./tests/readings_test.exe
```
