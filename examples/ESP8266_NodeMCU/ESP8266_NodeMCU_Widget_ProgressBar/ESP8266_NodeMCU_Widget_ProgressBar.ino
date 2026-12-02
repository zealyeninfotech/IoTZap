/*
  IoT Zap - Widget: PROGRESS BAR     (ESP8266 NodeMCU / generic dev board)

  A horizontal bar from Min to Max. This sketch uses it for two things that need no hardware:
    - wifi: WiFi signal quality in percent
    - job:  progress of a "task" that runs for 60 s and then restarts (replace with e.g. a
            3D-print, a timer, a download or a watering cycle)

  In the app:
    Pins:    wifi / Number (unit %)      job / Number (unit %)
    Widgets: Progress bar -> pin wifi, Min 0, Max 100
             Progress bar -> pin job,  Min 0, Max 100
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const uint32_t JOB_DURATION_MS = 60000;
uint32_t jobStart = 0;
uint32_t lastSend = 0;

void setup() {
  Serial.begin(115200);
  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);
  IoTZap.begin();
  jobStart = millis();
}

void loop() {
  IoTZap.loop();
  if (izEvery(lastSend, 2000)) {
    uint32_t elapsed = millis() - jobStart;
    if (elapsed >= JOB_DURATION_MS) { jobStart = millis(); elapsed = 0; }   // start the next run

    IoTZap.set("wifi", IoTZap.wifiQuality());
    IoTZap.set("job", (int)(100UL * elapsed / JOB_DURATION_MS));
    IoTZap.publishData();
  }
}
