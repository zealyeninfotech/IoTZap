/*
  IoT Zap - Widget: BATTERY     (ESP8266 NodeMCU / generic dev board)

  Shows the charge of a single LiPo / Li-ion cell (3.3 V empty ... 4.2 V full).
  A 4.2 V cell is too high for the ADC pin, so use a voltage divider of two equal resistors
  (100k + 100k): the pin then sees half of the battery voltage.

  Wiring on ESP8266 NodeMCU / generic dev board (to change a pin, edit its const line below):
      BAT_PIN  A0                 junction of a 100k + 100k divider:  battery+ --100k-- pin --100k-- GND
  NodeMCU / D1 mini already have a divider on A0 (0..3.2 V); the sketch accounts for it.
  Board note: D3 (GPIO 0), D4 (GPIO 2) and D8 (GPIO 15) are boot pins: do not hold them at the wrong level at power-up.
              A0 reads 0..3.2 V on NodeMCU boards (0..1 V on a bare ESP8266 chip).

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

const int BAT_PIN = A0;

const float DIVIDER_RATIO = 2.0;             // (R1 + R2) / R2 of YOUR divider (100k+100k -> 2.0)
const float CALIBRATION   = 1.00;            // multiply to fix small errors
const float V_EMPTY = 3.30, V_FULL = 4.20;

uint32_t lastSend = 0;

float readBatteryVolts() {
  float pinVolts;
long sum = 0;
for (int i = 0; i < 16; i++) sum += analogRead(BAT_PIN);
pinVolts = (sum / 16.0) / 1023.0 * 3.2;                              // NodeMCU: 3.2 V full scale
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
