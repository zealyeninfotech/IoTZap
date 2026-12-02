/*
  IoT Zap - Widget: BAR CHART     (ESP32-S3 (DevKitC-1))

  One bar per reading - best for amounts per period. This sketch counts how many times a
  button / pulse sensor fired during the last minute and sends that number once a minute
  (people passing, litres, kWh pulses, rain-gauge tips ...). Each minute becomes one bar.

  Wiring on ESP32-S3 (DevKitC-1) (to change a pin, edit its const line below):
      PULSE_PIN  GPIO 9             button to GND (pressed = counted); SIMULATE = true needs no wiring
  Board note: The on-board LED is an RGB LED driven through LED_BUILTIN (GPIO 48 on DevKitC-1 v1.0, GPIO 38 on v1.1).
              GPIO 19/20 are USB, 26-37 may be used by flash / PSRAM. For Serial over the USB port choose
              Tools > USB CDC On Boot > Enabled.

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

const int PULSE_PIN = 9;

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
