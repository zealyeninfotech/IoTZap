/*
  IoT Zap - Widget: LIVE (LINE) CHART     (ESP8266 NodeMCU / generic dev board)

  A line chart of one value over time. The chart draws every reading the app receives, so just
  send the value regularly. Simulated temperature here; swap readTemperature() for your sensor.

  In the app:
    Pin:     temp / Number (unit C)
    Widget:  Live chart -> pin temp   (X = time; "Points" = how many recent readings to show)
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

uint32_t lastSend = 0;

float readTemperature() {                    // replace with dht.readTemperature() etc.
  return 25.0 + 5.0 * sin(millis() / 15000.0) + random(-30, 30) / 100.0;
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
  if (izEvery(lastSend, 2000)) IoTZap.send("temp", readTemperature(), 1);
}
