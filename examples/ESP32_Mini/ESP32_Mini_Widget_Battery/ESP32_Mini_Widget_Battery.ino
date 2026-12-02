/*
  IoT Zap - Widget: BATTERY     (Wemos / LOLIN D1 mini ESP32)

  Shows the charge of a single LiPo / Li-ion cell (3.3 V empty ... 4.2 V full).
  A 4.2 V cell is too high for the ADC pin, so use a voltage divider of two equal resistors
  (100k + 100k): the pin then sees half of the battery voltage.

  Wiring on Wemos / LOLIN D1 mini ESP32 (to change a pin, edit its const line below):
      BAT_PIN  GPIO 36            junction of a 100k + 100k divider:  battery+ --100k-- pin --100k-- GND
  Board note: Pins D1=22, D2=21, D5=18, D6=19, D7=23, D8=5, D3=17, D4=16, D0=26 on the silkscreen.
              ADC1 = GPIO 36 (VP): check your board - any ADC1 pin (GPIO 32-39) works, ADC2 does not work with WiFi.

  Calibrate: measure the real battery voltage with a multimeter, compare it with "batv" in
  the app and adjust CALIBRATION until they match.

  In the app:
    Pins:    battery / Number (unit %)      batv / Number (unit V)
    Widgets: Battery -> pin battery, Min 0, Max 100        Value display -> pin batv
             Tip: Low alarm 20 turns the battery red.
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int BAT_PIN = 36;

const float DIVIDER_RATIO = 2.0;             // (R1 + R2) / R2 of YOUR divider (100k+100k -> 2.0)
const float CALIBRATION   = 1.00;            // multiply to fix small errors
const float V_EMPTY = 3.30, V_FULL = 4.20;

uint32_t lastSend = 0;

float readBatteryVolts() {
  float pinVolts;
uint32_t mv = 0;
for (int i = 0; i < 16; i++) mv += analogReadMilliVolts(BAT_PIN);   // factory-calibrated millivolts
pinVolts = (mv / 16.0) / 1000.0;
  return pinVolts * DIVIDER_RATIO * CALIBRATION;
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
  if (izEvery(lastSend, 10000)) {
    float v = readBatteryVolts();
    float pct = constrain((v - V_EMPTY) / (V_FULL - V_EMPTY) * 100.0, 0, 100);
    IoTZap.set("battery", pct, 0);
    IoTZap.set("batv", v, 2);
    IoTZap.publishData();
  }
}
