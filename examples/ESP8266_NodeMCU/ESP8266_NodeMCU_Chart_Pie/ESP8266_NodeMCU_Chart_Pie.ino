/*
  IoT Zap - Widget: PIE CHART (one slice per value / key)     (ESP8266 NodeMCU / generic dev board)

  Shows how a total is split. This sketch reports how many seconds three loads were on today
  (e.g. light, fan, pump) and the pie shows each one's share. Slices = the main pin + the
  "extra keys" of the widget (the latest value of each key).
  The run times are simulated; with real loads count the seconds a relay was switched on.

  In the app:
    Pins:    light / Number     fan / Number     pump / Number
    Widget:  Pie chart -> pin light, extra keys: fan, pump     (mode: latest value of several keys)
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

uint32_t onSeconds[3] = {0, 0, 0};           // light, fan, pump
uint32_t lastSecond = 0, lastSend = 0;

void setup() {
  Serial.begin(115200);
  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);
  IoTZap.begin();
}

void loop() {
  IoTZap.loop();

  if (izEvery(lastSecond, 1000)) {           // count run time once a second
    // Real hardware: if (relayIsOn) onSeconds[n]++;
    onSeconds[0] += (random(0, 10) < 6);     // simulated: light on 60 % of the time
    onSeconds[1] += (random(0, 10) < 3);     // fan 30 %
    onSeconds[2] += (random(0, 10) < 1);     // pump 10 %
  }

  if (izEvery(lastSend, 5000)) {
    IoTZap.set("light", (unsigned long)onSeconds[0]);
    IoTZap.set("fan", (unsigned long)onSeconds[1]);
    IoTZap.set("pump", (unsigned long)onSeconds[2]);
    IoTZap.publishData();
  }
}
