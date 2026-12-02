/*
  IoT Zap - Widget: PIE CHART (one slice per recent reading)     (ESP8266 NodeMCU / generic dev board)

  In "readings" mode the pie takes ONE pin and makes a slice for each of its last N readings.
  Handy for "share of the last 8 measurements", e.g. how the water use of the last 8 showers
  compares. The device just keeps sending a value for the same pin.

  In the app:
    Pin:     litres / Number
    Widget:  Pie chart -> pin litres, chart mode: "one slice per recent reading", Points 8
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

uint32_t lastSend = 0;

void setup() {
  Serial.begin(115200);
  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);
  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
  if (izEvery(lastSend, 4000)) {
    IoTZap.send("litres", random(20, 90));    // replace with a flow-sensor total of the last event
  }
}
