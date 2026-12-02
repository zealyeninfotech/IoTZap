/*
  IoT Zap - Widget: VALUE + TREND (sparkline)     (ESP32-C3 (DevKitM-1))

  Shows the latest number with a small history line. Great for a light sensor (LDR) where
  you care about "is it getting brighter or darker?".

  Wiring on ESP32-C3 (DevKitM-1) (to change a pin, edit its const line below):
      LDR_PIN  GPIO 3             LDR between 3V3 and the pin, 10k from the pin to GND
  Board note: The on-board LED is an RGB LED driven through LED_BUILTIN. GPIO 2, 8, 9 are boot-strapping pins.
              For Serial over the USB port choose Tools > USB CDC On Boot > Enabled.

  In the app:
    Pin:     light / Number (unit %)
    Widget:  Value + trend -> pin light, unit %
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int LDR_PIN = 3;  const int ADC_MAX = 4095;

float smoothed = -1;
uint32_t lastRead = 0, lastSend = 0;

void setup() {
  Serial.begin(115200);
  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);
  IoTZap.begin();
}

void loop() {
  IoTZap.loop();

  if (izEvery(lastRead, 200)) {              // read often, smooth it, send rarely
    float pct = analogRead(LDR_PIN) * 100.0 / ADC_MAX;
    smoothed = (smoothed < 0) ? pct : smoothed * 0.9 + pct * 0.1;     // exponential moving average
  }
  if (smoothed >= 0 && izEvery(lastSend, 3000)) IoTZap.send("light", smoothed, 0);
}
