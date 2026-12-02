/*
  IoT Zap - Widget: MULTI-LINE CHART     (ESP8266 NodeMCU / generic dev board)

  Several values on one chart. The main pin is the first line; the others are listed in the
  widget's "extra keys". Send all of them (in one message) and the chart draws one line each.
  Here: temperature, humidity and the dew point computed from the two.

  In the app:
    Pins:    temp / Number     hum / Number     dew / Number
    Widget:  Multi-line chart -> pin temp, extra keys: hum, dew
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

uint32_t lastSend = 0;

// Magnus formula, good for 0..60 C
float dewPoint(float t, float rh) {
  const float a = 17.62, b = 243.12;
  float g = log(rh / 100.0) + (a * t) / (b + t);
  return b * g / (a - g);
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
  if (izEvery(lastSend, 3000)) {
    float t = 26 + 4 * sin(millis() / 18000.0);          // replace with sensor readings
    float h = 60 + 15 * sin(millis() / 25000.0 + 1);
    IoTZap.set("temp", t, 1);
    IoTZap.set("hum", h, 0);
    IoTZap.set("dew", dewPoint(t, h), 1);
    IoTZap.publishData();
  }
}
