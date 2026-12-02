/*
  IoT Zap - Widget: LINE / AREA / BAR CHART with another value as X     (ESP8266 NodeMCU / generic dev board)

  Instead of time on the X axis, a chart can plot one value against another - for example
  temperature (Y) by humidity (X), or a sensor reading by the supply voltage.
  The device must send BOTH values in the SAME message, so each reading has a matching X.

  In the app:
    Pins:    temp / Number       hum / Number
    Widget:  Live chart -> pin temp, "X axis" = hum   (the chart shows temp for each humidity)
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
  if (izEvery(lastSend, 2000)) {
    float hum = 55 + 25 * sin(millis() / 12000.0);              // simulated, replace with sensor values
    float temp = 30 - hum * 0.15 + random(-20, 20) / 100.0;     // temperature falls as humidity rises
    IoTZap.set("temp", temp, 1);
    IoTZap.set("hum", hum, 0);
    IoTZap.publishData();                                       // one message with both values
  }
}
