/*
  IoT Zap - Widget: AREA CHART     (ESP8266 NodeMCU / generic dev board)

  Like the line chart, but the area below the line is filled - good for "how much" values such as
  humidity, light level, soil moisture or power.

  In the app:
    Pin:     hum / Number (unit %)
    Widget:  Area chart -> pin hum
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

uint32_t lastSend = 0;

float readHumidity() {                       // replace with dht.readHumidity()
  return 60.0 + 20.0 * sin(millis() / 20000.0) + random(-100, 100) / 100.0;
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
  if (izEvery(lastSend, 2000)) IoTZap.send("hum", readHumidity(), 0);
}
