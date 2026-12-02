/*
  IoT Zap - Widget: VALUE + TREND (sparkline)     (ESP8266 NodeMCU / generic dev board)

  Shows the latest number with a small history line. Great for a light sensor (LDR) where
  you care about "is it getting brighter or darker?".

  Wiring on ESP8266 NodeMCU / generic dev board (to change a pin, edit its const line below):
      LDR_PIN  A0                 LDR between 3V3 and the pin, 10k from the pin to GND
  Board note: D3 (GPIO 0), D4 (GPIO 2) and D8 (GPIO 15) are boot pins: do not hold them at the wrong level at power-up.
              A0 reads 0..3.2 V on NodeMCU boards (0..1 V on a bare ESP8266 chip).

  In the app:
    Pin:     light / Number (unit %)
    Widget:  Value + trend -> pin light, unit %
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int LDR_PIN = A0;  const int ADC_MAX = 1023;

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
