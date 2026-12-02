/*
  IoT Zap - Widget: BAR CHART     (ESP8266 NodeMCU / generic dev board)

  One bar per reading - best for amounts per period. This sketch counts how many times a
  button / pulse sensor fired during the last minute and sends that number once a minute
  (people passing, litres, kWh pulses, rain-gauge tips ...). Each minute becomes one bar.

  Wiring on ESP8266 NodeMCU / generic dev board (to change a pin, edit its const line below):
      PULSE_PIN  D5 (GPIO 14)       button to GND (pressed = counted); SIMULATE = true needs no wiring
  Board note: D3 (GPIO 0), D4 (GPIO 2) and D8 (GPIO 15) are boot pins: do not hold them at the wrong level at power-up.
              A0 reads 0..3.2 V on NodeMCU boards (0..1 V on a bare ESP8266 chip).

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

const int PULSE_PIN = D5;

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
