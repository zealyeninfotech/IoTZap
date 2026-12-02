/*
  IoT Zap - Basic 02: receive commands from the app     (all ESP32 / ESP8266 boards)

  Prints every command a widget sends. Use it to see exactly what each of your
  widgets produces (key and value) before you write real code.

  In the app: add any control widget (switch, slider, button ...), then operate it.
  The Serial Monitor (115200) shows:   command relay1 = 1
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";   // dashboard menu > Device setup info

void setup() {
  Serial.begin(115200);
  IoTZap.debug(true);
  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX, "home/data", "home/cmd");

  // onAny() is called for every key of every command.
  IoTZap.onAny([](const String& key, const String& value) {
    Serial.printf("Widget sent  %s = %s\n", key.c_str(), value.c_str());
  });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
}
