/*
  IoT Zap - Widget: STEPPER (+ / -)     (ESP-01 / ESP-01S (ESP8266))

  A thermostat: the stepper sets the target temperature in 0.5 degree steps; the sketch
  switches a heater relay with 0.5 degree hysteresis. The current target is sent back so
  the stepper shows the value that is really in use.

  Wiring on ESP-01 / ESP-01S (ESP8266) (to change a pin, edit its const line below):
      HEATER_PIN  GPIO 0             relay IN of the heater
  The temperature is simulated; replace readTemperature() with a DHT22 / DS18B20 reading.
  Board note: ESP-01 only exposes GPIO 0 and GPIO 2 (and TX/RX). GPIO 0 must be HIGH and GPIO 2 HIGH at boot:
              keep relays / sensors from pulling them LOW while the board starts. No analog input on this module,
              so examples that need an ADC or more than two pins are not generated for it.

  In the app:
    Pins:    target / Number        temp / Number        heater / Boolean
    Widgets: Stepper -> pin target, Min 10, Max 35, Step 0.5, unit C
             Value display -> pin temp,   LED -> pin heater
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int HEATER_PIN = 0;

float target = 22.0;
bool heaterOn = false;
float simTemp = 21.0;                        // simulated room temperature
uint32_t lastTick = 0;

float readTemperature() {                    // replace with a real sensor
  simTemp += heaterOn ? 0.15 : -0.10;
  return simTemp;
}

void setup() {
  Serial.begin(115200);
  pinMode(HEATER_PIN, OUTPUT);
  digitalWrite(HEATER_PIN, LOW);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);

  IoTZap.on("target", [](const String& v) {
    target = constrain(v.toFloat(), 10.0f, 35.0f);
    IoTZap.send("target", target, 1);
  });
  IoTZap.onConnect([]() { IoTZap.send("target", target, 1); });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();

  if (izEvery(lastTick, 3000)) {
    float t = readTemperature();
    if (t < target - 0.5) heaterOn = true;
    else if (t > target + 0.5) heaterOn = false;
    digitalWrite(HEATER_PIN, heaterOn ? HIGH : LOW);

    IoTZap.set("temp", t, 1);
    IoTZap.set("heater", heaterOn ? 1 : 0);
    IoTZap.publishData();
  }
}
