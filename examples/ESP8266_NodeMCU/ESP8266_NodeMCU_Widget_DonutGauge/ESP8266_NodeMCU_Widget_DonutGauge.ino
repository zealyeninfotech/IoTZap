/*
  IoT Zap - Widget: DONUT GAUGE     (ESP8266 NodeMCU / generic dev board)

  A ring that fills with a percentage. This sketch needs no extra hardware: it shows how
  much of the board's memory (heap) and program flash is in use.

  In the app:
    Pins:    heap / Number (unit %)       flash / Number (unit %)
    Widgets: Donut gauge -> pin heap, Min 0, Max 100
             Donut gauge -> pin flash, Min 0, Max 100
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

uint32_t lastSend = 0;

float heapUsedPercent() {
float total = 81920.0;                     // the ESP8266 has about 80 KB of user RAM
  return 100.0 * (total - ESP.getFreeHeap()) / total;
}

float flashUsedPercent() {
  float used = ESP.getSketchSize();
  float freeSpace = ESP.getFreeSketchSpace();
  return 100.0 * used / (used + freeSpace);
}

void setup() {
  Serial.begin(115200);
  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);
  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
  if (izEvery(lastSend, 5000)) {
    IoTZap.set("heap", heapUsedPercent(), 0);
    IoTZap.set("flash", flashUsedPercent(), 0);
    IoTZap.publishData();
  }
}
