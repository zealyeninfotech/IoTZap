/*
  IoT Zap - HIGH / LOW ALARMS on any widget     (all ESP32 / ESP8266 boards)

  Every output widget (value, gauge, tank, thermometer, battery ...) has a High and a Low alarm
  limit in its settings. When the value reaches a limit the widget turns the colour you picked
  (red by default) and shows HIGH or LOW. The DEVICE does nothing special - it just sends values.

  This sketch sends a temperature that slowly sweeps from 10 to 40 C so you can watch both
  alarms trigger. Add an automation to be notified when the phone is in your pocket.

  In the app:
    Pin:     temp / Number (unit C)
    Widget:  Gauge (or Thermometer / Value display) -> pin temp, Min 0, Max 50
             Alarm: High = 35, Low = 15, colour red
    Automation (menu > Automations): IF temp is greater than 35 THEN show notification
             "Too hot!"   (cooldown 60 s so it doesn't repeat every reading)
    Automation with repeat: IF temp <= 15, 10 times in a row  THEN notify  (ignores single bad readings)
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
    float t = 25 + 15 * sin(millis() / 40000.0);       // sweeps 10 .. 40 C, one lap = about 4 minutes
    IoTZap.send("temp", t, 1);
  }
}
