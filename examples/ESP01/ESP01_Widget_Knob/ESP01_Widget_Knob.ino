/*
  IoT Zap - Widget: KNOB     (ESP-01 / ESP-01S (ESP8266))

  A rotary knob sets a fan / motor speed in percent. Speeds below 15 % are too weak to
  start most small fans, so the sketch gives a short "kick" before settling on the speed.

  Wiring on ESP-01 / ESP-01S (ESP8266) (to change a pin, edit its const line below):
      FAN_PIN  GPIO 0             MOSFET / motor-driver PWM input (share GND)
  Board note: ESP-01 only exposes GPIO 0 and GPIO 2 (and TX/RX). GPIO 0 must be HIGH and GPIO 2 HIGH at boot:
              keep relays / sensors from pulling them LOW while the board starts. No analog input on this module,
              so examples that need an ADC or more than two pins are not generated for it.

  In the app:
    Pin:     fan / Number
    Widget:  Knob -> pin fan, Min 0, Max 100, unit %
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int FAN_PIN = 0;

int currentSpeed = 0;

void setFan(int percent) {
  percent = constrain(percent, 0, 100);
  if (currentSpeed == 0 && percent > 0 && percent < 40) {   // starting from standstill: kick first
    analogWrite(FAN_PIN, 255);
    delay(250);
  }
  analogWrite(FAN_PIN, map(percent, 0, 100, 0, 255));
  currentSpeed = percent;
  IoTZap.send("fan", percent);
}

void setup() {
  Serial.begin(115200);
  pinMode(FAN_PIN, OUTPUT);
analogWriteRange(255);
  analogWrite(FAN_PIN, 0);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);

  IoTZap.on("fan", [](const String& v) { setFan(v.toInt()); });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
}
