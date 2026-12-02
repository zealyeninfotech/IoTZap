/*
  IoT Zap - Widget: SPEEDOMETER     (ESP-01 / ESP-01S (ESP8266))

  A bike-style dial. Speed is measured with a hall / reed sensor that pulses once per wheel turn:
      speed (km/h) = pulses per second * wheel circumference (m) * 3.6

  SIMULATE = true makes up a speed so you can see the dial without any hardware.

  Wiring on ESP-01 / ESP-01S (ESP8266) (to change a pin, edit its const line below):
      HALL_PIN  GPIO 0             hall sensor / reed switch to GND (INPUT_PULLUP) - only needed when SIMULATE = false
  Board note: ESP-01 only exposes GPIO 0 and GPIO 2 (and TX/RX). GPIO 0 must be HIGH and GPIO 2 HIGH at boot:
              keep relays / sensors from pulling them LOW while the board starts. No analog input on this module,
              so examples that need an ADC or more than two pins are not generated for it.

  In the app:
    Pins:    speed / Number (unit km/h)       rpm / Number
    Widgets: Speedometer -> pin speed, Min 0, Max 60, unit km/h
             Value display -> pin rpm
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const bool  SIMULATE = true;
const float WHEEL_CIRCUMFERENCE_M = 2.1;     // 26" bike wheel is about 2.1 m

const int HALL_PIN = 0;

volatile uint32_t pulses = 0;
volatile uint32_t lastPulseUs = 0;

void IRAM_ATTR onPulse() {                   // runs on every wheel turn
  uint32_t now = micros();
  if (now - lastPulseUs > 5000) {            // ignore contact bounce (< 5 ms)
    pulses++;
    lastPulseUs = now;
  }
}

uint32_t lastSend = 0;
uint32_t lastMeasure = 0;

void setup() {
  Serial.begin(115200);
  pinMode(HALL_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(HALL_PIN), onPulse, FALLING);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);
  IoTZap.begin();
  lastMeasure = millis();
}

void loop() {
  IoTZap.loop();

  if (izEvery(lastSend, 1000)) {
    float kmh, rpm;
    if (SIMULATE) {
      kmh = 25 + 20 * sin(millis() / 6000.0);                 // 5..45 km/h
      rpm = kmh / 3.6 / WHEEL_CIRCUMFERENCE_M * 60.0;
    } else {
      noInterrupts();
      uint32_t n = pulses;
      pulses = 0;
      interrupts();
      float seconds = (millis() - lastMeasure) / 1000.0;
      lastMeasure = millis();
      float perSecond = n / seconds;
      kmh = perSecond * WHEEL_CIRCUMFERENCE_M * 3.6;
      rpm = perSecond * 60.0;
    }
    IoTZap.set("speed", kmh, 1);
    IoTZap.set("rpm", rpm, 0);
    IoTZap.publishData();
  }
}
