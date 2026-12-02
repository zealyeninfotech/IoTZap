/*
  IoT Zap - Widget: SLIDER     (ESP32-C3 (DevKitM-1))

  A slider dims an LED (PWM). The slider sends its number when you let go.

  Wiring on ESP32-C3 (DevKitM-1) (to change a pin, edit its const line below):
      LED_PIN  GPIO 4             external LED + 220 ohm resistor to GND
  Board note: The on-board LED is an RGB LED driven through LED_BUILTIN. GPIO 2, 8, 9 are boot-strapping pins.
              For Serial over the USB port choose Tools > USB CDC On Boot > Enabled.

  In the app:
    Pin:     brightness / Number
    Widget:  Slider -> pin brightness, Min 0, Max 100, Step 1, unit %
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int LED_PIN = 4;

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
