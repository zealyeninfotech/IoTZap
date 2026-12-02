/*
  IoT Zap - Widget: GAUGE     (ESP8266 NodeMCU / generic dev board)

  A half-circle gauge for any value with a known range. Here: a potentiometer (or any
  0..3.3 V analog sensor such as a soil-moisture probe) shown as 0..100 %.

  Wiring on ESP8266 NodeMCU / generic dev board (to change a pin, edit its const line below):
      SENSOR_PIN  A0                 potentiometer middle pin (outer pins to 3V3 and GND), or any 0..3.3 V sensor
  Board note: D3 (GPIO 0), D4 (GPIO 2) and D8 (GPIO 15) are boot pins: do not hold them at the wrong level at power-up.
              A0 reads 0..3.2 V on NodeMCU boards (0..1 V on a bare ESP8266 chip).

  In the app:
    Pin:     level / Number
    Widget:  Gauge -> pin level, Min 0, Max 100, unit %
             Tip: set High alarm 90 and Low alarm 10 on the widget - it turns red and shows HIGH / LOW.
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int SENSOR_PIN = A0;
const int ADC_MAX = 1023;

uint32_t lastSend = 0;

float readPercent() {
  long sum = 0;
  for (int i = 0; i < 16; i++) sum += analogRead(SENSOR_PIN);   // average 16 reads: removes noise
  return (sum / 16.0) * 100.0 / ADC_MAX;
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
  if (izEvery(lastSend, 2000)) IoTZap.send("level", readPercent(), 0);
}
