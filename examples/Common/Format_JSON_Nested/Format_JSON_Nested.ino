/*
  IoT Zap - Data format: JSON with NESTED keys     (all ESP32 / ESP8266 boards)

  Project > Parsing: JSON. A pin key can reach into objects and arrays with dots:
      {"room":{"temp":24.5,"hum":51},"power":{"watts":120},"samples":[10,20,30]}
         pin key "room.temp"   -> 24.5
         pin key "power.watts" -> 120
         pin key "samples.1"   -> 20        (array items are counted from 0)
  This lets one device report many sensors in one tidy message.

  In the app:
    Pins:    room.temp / Number     room.hum / Number     power.watts / Number     samples.1 / Number
    Widgets: any output widget on each pin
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
    // IoTZap.data is an ArduinoJson document - build any structure you like.
    IoTZap.data["room"]["temp"] = 24.5 + random(-10, 10) / 10.0;
    IoTZap.data["room"]["hum"]  = 51 + random(-3, 3);
    IoTZap.data["power"]["watts"] = 120 + random(-15, 15);
    JsonArray samples = IoTZap.data["samples"].to<JsonArray>();
    samples.add(10);
    samples.add(20 + random(0, 5));
    samples.add(30);
    IoTZap.publishData();
  }
}
