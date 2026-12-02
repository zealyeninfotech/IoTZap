/*
  IoT Zap - Widget: SLIDER     (ESP32 DevKit (ESP32-WROOM))

  A slider dims an LED (PWM). The slider sends its number when you let go.

  Wiring on ESP32 DevKit (ESP32-WROOM) (to change a pin, edit its const line below):
      LED_PIN  GPIO 26            external LED + 220 ohm resistor to GND
  Board note: GPIO 34-39 are input only; ADC1 (GPIO 32-39) works together with WiFi, ADC2 does not.

  In the app:
    Pin:     brightness / Number
    Widget:  Slider -> pin brightness, Min 0, Max 100, Step 1, unit %
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int LED_PIN = 26;

void setBrightness(int percent) {
  percent = constrain(percent, 0, 100);
  analogWrite(LED_PIN, map(percent, 0, 100, 0, 255));
  IoTZap.send("brightness", percent);                  // echo, so the slider shows the applied value
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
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
