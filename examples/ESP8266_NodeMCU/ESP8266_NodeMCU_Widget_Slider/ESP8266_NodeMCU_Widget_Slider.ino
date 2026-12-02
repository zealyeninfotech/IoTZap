/*
  IoT Zap - Widget: SLIDER     (ESP8266 NodeMCU / generic dev board)

  A slider dims an LED (PWM). The slider sends its number when you let go.

  Wiring on ESP8266 NodeMCU / generic dev board (to change a pin, edit its const line below):
      LED_PIN  D1 (GPIO 5)        external LED + 220 ohm resistor to GND
  Board note: D3 (GPIO 0), D4 (GPIO 2) and D8 (GPIO 15) are boot pins: do not hold them at the wrong level at power-up.
              A0 reads 0..3.2 V on NodeMCU boards (0..1 V on a bare ESP8266 chip).

  In the app:
    Pin:     brightness / Number
    Widget:  Slider -> pin brightness, Min 0, Max 100, Step 1, unit %
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int LED_PIN = D1;

void setBrightness(int percent) {
  percent = constrain(percent, 0, 100);
  analogWrite(LED_PIN, map(percent, 0, 100, 0, 255));
  IoTZap.send("brightness", percent);                  // echo, so the slider shows the applied value
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
analogWriteRange(255);                               // same 0..255 range as ESP32
  analogWrite(LED_PIN, 0);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);

  IoTZap.on("brightness", [](const String& v) { setBrightness(v.toInt()); });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
}
