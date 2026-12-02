/*
  IoT Zap - Widget: GAUGE     (Wemos / LOLIN D1 mini ESP32)

  A half-circle gauge for any value with a known range. Here: a potentiometer (or any
  0..3.3 V analog sensor such as a soil-moisture probe) shown as 0..100 %.

  Wiring on Wemos / LOLIN D1 mini ESP32 (to change a pin, edit its const line below):
      SENSOR_PIN  GPIO 36            potentiometer middle pin (outer pins to 3V3 and GND), or any 0..3.3 V sensor
  Board note: Pins D1=22, D2=21, D5=18, D6=19, D7=23, D8=5, D3=17, D4=16, D0=26 on the silkscreen.
              ADC1 = GPIO 36 (VP): check your board - any ADC1 pin (GPIO 32-39) works, ADC2 does not work with WiFi.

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

const int SENSOR_PIN = 36;
const int ADC_MAX = 4095;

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
