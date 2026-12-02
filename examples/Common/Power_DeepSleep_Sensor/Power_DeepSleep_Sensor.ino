/*
  IoT Zap - POWER: deep-sleep battery sensor     (all ESP32 / ESP8266 boards)

  Wake up -> connect -> send one reading -> sleep again. A board running on batteries can last
  months this way. The reading is sent with the MQTT "retain" flag, so the app shows the last
  value at once, even if it was opened while the board was asleep.

  Remember: a sleeping board can NOT receive commands. Use this for sensors, not for switches.

  ESP8266: connect GPIO 16 (D0) to RST, otherwise it never wakes up.
  Wake-up interval: SLEEP_SECONDS (here 5 minutes).

  In the app:
    Pins:    temp / Number     battery / Number (%)
    Widgets: Value display -> temp,  Battery -> battery
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const uint32_t SLEEP_SECONDS = 300;
const uint32_t CONNECT_TIMEOUT_MS = 15000;

float readTemperature() { return 22.0 + random(0, 40) / 10.0; }     // replace with a real sensor
int   readBatteryPercent() { return 80; }                            // see Widget_Battery

void goToSleep() {
  Serial.println("sleeping...");
  Serial.flush();
  ESP.deepSleep((uint64_t)SLEEP_SECONDS * 1000000ULL);
}

void setup() {
  Serial.begin(115200);
  IoTZap.debug(true);
  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);
  IoTZap.setRetain(true);                    // the broker keeps the last value for the app
  IoTZap.begin();                            // waits for WiFi (up to 20 s)

  // wait for the MQTT connection
  uint32_t t0 = millis();
  while (!IoTZap.connected() && millis() - t0 < CONNECT_TIMEOUT_MS) { IoTZap.loop(); delay(50); }

  if (IoTZap.connected()) {
    IoTZap.set("temp", readTemperature(), 1);
    IoTZap.set("battery", readBatteryPercent());
    IoTZap.publishData();
    for (int i = 0; i < 10; i++) { IoTZap.loop(); delay(20); }       // let the message leave
  }
  goToSleep();                               // also when it could not connect: try again next time
}

void loop() {
  // never reached - the board restarts from setup() after every sleep
}
