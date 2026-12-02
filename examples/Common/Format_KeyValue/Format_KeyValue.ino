/*
  IoT Zap - Data format: KEY=VALUE     (all ESP32 / ESP8266 boards)

  Project > Parsing: Key=Value, separator ","   ->   temp=28.4,hum=65,door=1
  Light on memory and easy to read in a serial monitor. The pin key is the text before "=".

  In the app:
    Parsing:  Key=Value      Separator: ,
    Pins:     temp / Number     hum / Number     door / Boolean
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

  IoTZap.setDataFormat(IZ_DATA_KEYVALUE);    // set()/publishData() now produce key=value text
  IoTZap.setSeparator(',');                  // must match the project's separator

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
  if (izEvery(lastSend, 4000)) {
    IoTZap.set("temp", 24.0 + random(0, 50) / 10.0, 1);
    IoTZap.set("hum", 50 + random(0, 20));
    IoTZap.set("door", random(0, 2));
    IoTZap.publishData();                    // temp=26.3,hum=58,door=1
  }
}
