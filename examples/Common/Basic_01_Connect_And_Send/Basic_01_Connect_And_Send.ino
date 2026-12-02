/*
  IoT Zap - Basic 01: connect and send data     (all ESP32 / ESP8266 boards)

  The smallest useful sketch: join WiFi, connect to the broker and send
  three values every 5 seconds. No sensors needed.

  In the app (Project):
    - Broker / port / transport: same as below (MQTT TCP, port 1883)
    - Parsing: JSON
    - Pins (key / type):  counter / Number,  uptime / Number,  rssi / Number
    - Add a "Value display" widget for each pin.
*/
#include <IoTZap.h>

// ---- your settings -------------------------------------------------------
const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
// Copy from the app: dashboard menu > Device setup info (everything in front of "home/data")
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";
// --------------------------------------------------------------------------

uint32_t lastSend = 0;
int counter = 0;

void setup() {
  Serial.begin(115200);
  IoTZap.debug(true);                       // prints what happens to the Serial Monitor
  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX, "home/data", "home/cmd");
  IoTZap.begin();
}

void loop() {
  IoTZap.loop();                            // keeps WiFi + MQTT alive (call it often)

  if (izEvery(lastSend, 5000)) {
    IoTZap.set("counter", ++counter);       // collect values ...
    IoTZap.set("uptime", (long)(millis() / 1000));
    IoTZap.set("rssi", WiFi.RSSI());
    IoTZap.publishData();                   // ... and send them as ONE message: {"counter":1,"uptime":5,"rssi":-60}
  }
}
