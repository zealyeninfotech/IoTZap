/*
  IoT Zap - Data format: PLAIN TEXT PER TOPIC     (all ESP32 / ESP8266 boards)

  Project > Parsing: Plain text per topic. Every value is its own tiny message on its own topic:
      iz/<you>/<project>/home/data/temp   ->  28.4
      iz/<you>/<project>/home/data/hum    ->  65
  The pin's "Sub-topic" tells the app which topic belongs to which pin. This is how many simple
  Tasmota / ESPHome-style devices and shell scripts publish, and it needs no JSON at all.

  In the app:
    Parsing:  Plain text per topic       Data topic: home/data
    Pins:     temp / Number, Sub-topic "temp"
              hum  / Number, Sub-topic "hum"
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
  IoTZap.setProject(IZ_PREFIX, "home/data", "home/cmd");
  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
  if (izEvery(lastSend, 4000)) {
    IoTZap.sendRaw("temp", String(24.0 + random(0, 50) / 10.0, 1));   // -> .../home/data/temp
    IoTZap.sendRaw("hum", String(50 + random(0, 20)));                // -> .../home/data/hum
  }
}
