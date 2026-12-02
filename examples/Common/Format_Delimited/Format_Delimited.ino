/*
  IoT Zap - Data format: DELIMITED LIST     (all ESP32 / ESP8266 boards)

  Project > Parsing: Delimited list, separator ","   ->   28.4,65,1
  The smallest possible message: values only, in a fixed order. Each pin has a "Position"
  (0 = first item). You build the text yourself and send it with sendText().

  In the app:
    Parsing:  Delimited list      Separator: ,
    Pins:     temp / Number, position 0
              hum  / Number, position 1
              door / Boolean, position 2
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
    float temp = 24.0 + random(0, 50) / 10.0;
    int hum = 50 + random(0, 20);
    int door = random(0, 2);

    String list = String(temp, 1) + "," + String(hum) + "," + String(door);   // "26.3,58,1"
    IoTZap.sendText(list);
  }
}
