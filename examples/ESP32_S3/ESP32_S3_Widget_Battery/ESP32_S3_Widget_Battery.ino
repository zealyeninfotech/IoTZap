/*
  IoT Zap - Widget: BATTERY     (ESP32-S3 (DevKitC-1))

  Shows the charge of a single LiPo / Li-ion cell (3.3 V empty ... 4.2 V full).
  A 4.2 V cell is too high for the ADC pin, so use a voltage divider of two equal resistors
  (100k + 100k): the pin then sees half of the battery voltage.

  Wiring on ESP32-S3 (DevKitC-1) (to change a pin, edit its const line below):
      BAT_PIN  GPIO 1             junction of a 100k + 100k divider:  battery+ --100k-- pin --100k-- GND
  Board note: The on-board LED is an RGB LED driven through LED_BUILTIN (GPIO 48 on DevKitC-1 v1.0, GPIO 38 on v1.1).
              GPIO 19/20 are USB, 26-37 may be used by flash / PSRAM. For Serial over the USB port choose
              Tools > USB CDC On Boot > Enabled.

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

const int BAT_PIN = 1;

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
