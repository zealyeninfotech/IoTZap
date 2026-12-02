/*
  IoT Zap - Widget: BAR CHART     (Wemos / LOLIN D1 mini ESP32)

  One bar per reading - best for amounts per period. This sketch counts how many times a
  button / pulse sensor fired during the last minute and sends that number once a minute
  (people passing, litres, kWh pulses, rain-gauge tips ...). Each minute becomes one bar.

  Wiring on Wemos / LOLIN D1 mini ESP32 (to change a pin, edit its const line below):
      PULSE_PIN  GPIO 16            button to GND (pressed = counted); SIMULATE = true needs no wiring
  Board note: Pins D1=22, D2=21, D5=18, D6=19, D7=23, D8=5, D3=17, D4=16, D0=26 on the silkscreen.
              ADC1 = GPIO 36 (VP): check your board - any ADC1 pin (GPIO 32-39) works, ADC2 does not work with WiFi.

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

const int PULSE_PIN = 16;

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
