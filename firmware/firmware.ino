#include "irrigation.hpp"

const int SENSOR_PIN = A0;
const int RELAY_PIN = 7;

// Many relay modules switch on when the pin is LOW. Swap these two if yours is the opposite.
const int RELAY_ON = LOW;
const int RELAY_OFF = HIGH;

IrrigationController controller;

void setup() {
    digitalWrite(RELAY_PIN, RELAY_OFF);  // set before pinMode so the pump does not twitch at boot
    pinMode(RELAY_PIN, OUTPUT);
    pinMode(LED_BUILTIN, OUTPUT);
    Serial.begin(9600);
}

void loop() {
    int raw = analogRead(SENSOR_PIN);
    controller.update(raw, millis());

    digitalWrite(RELAY_PIN, controller.pumpOn() ? RELAY_ON : RELAY_OFF);
    digitalWrite(LED_BUILTIN, controller.state() == State::Fault ? HIGH : LOW);

    Serial.print("raw=");
    Serial.print(raw);
    Serial.print(" moisture=");
    Serial.print(moisturePercent(raw));
    Serial.print("% state=");
    Serial.println(stateName(controller.state()));

    delay(500);
}
