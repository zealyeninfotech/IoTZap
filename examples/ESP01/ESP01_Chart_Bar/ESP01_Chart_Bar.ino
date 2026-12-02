/*
  IoT Zap - Widget: BAR CHART     (ESP-01 / ESP-01S (ESP8266))

  One bar per reading - best for amounts per period. This sketch counts how many times a
  button / pulse sensor fired during the last minute and sends that number once a minute
  (people passing, litres, kWh pulses, rain-gauge tips ...). Each minute becomes one bar.

  Wiring on ESP-01 / ESP-01S (ESP8266) (to change a pin, edit its const line below):
      PULSE_PIN  GPIO 0             button to GND (pressed = counted); SIMULATE = true needs no wiring
  Board note: ESP-01 only exposes GPIO 0 and GPIO 2 (and TX/RX). GPIO 0 must be HIGH and GPIO 2 HIGH at boot:
              keep relays / sensors from pulling them LOW while the board starts. No analog input on this module,
              so examples that need an ADC or more than two pins are not generated for it.

  In the app:
    Pin:     events / Number
    Widget:  Bar chart -> pin events   (Points = 12 shows the last 12 minutes)
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const bool SIMULATE = true;
const uint32_t PERIOD_MS = 60000;            // one bar per minute (use 10000 to test faster)

const int PULSE_PIN = 0;

volatile uint32_t events = 0;
volatile uint32_t lastEventMs = 0;
uint32_t lastSend = 0, lastFake = 0;

void IRAM_ATTR onEvent() {
  uint32_t now = millis();
  if (now - lastEventMs > 50) { events++; lastEventMs = now; }     // 50 ms debounce
}

void setup() {
  Serial.begin(115200);
  pinMode(PULSE_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PULSE_PIN), onEvent, FALLING);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);
  IoTZap.begin();
}

void loop() {
  IoTZap.loop();

  if (SIMULATE && izEvery(lastFake, 1500) && random(0, 3) > 0) events++;

  if (izEvery(lastSend, PERIOD_MS)) {
    noInterrupts();
    uint32_t n = events;
    events = 0;
    interrupts();
    IoTZap.send("events", (unsigned long)n);
  }
}
