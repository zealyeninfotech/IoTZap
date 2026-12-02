/*
  IoT Zap - Basic LED: control the on-board LED from the app     (Wemos / LOLIN D1 mini ESP32)

  A switch turns the on-board LED on/off. The sketch reports the real LED state
  back, so the app's switch and LED widgets always show the truth - even when
  the command came from an automation or another phone.

  In the app:
    Pins:     led / Boolean          (one pin is used for both directions)
    Widgets:  Switch  -> pin "led", on value 1, off value 0
              LED     -> pin "led"

  Wiring on Wemos / LOLIN D1 mini ESP32 (to change a pin, edit its const line below):
      LED_PIN  GPIO 2             on-board LED
  Board note: Pins D1=22, D2=21, D5=18, D6=19, D7=23, D8=5, D3=17, D4=16, D0=26 on the silkscreen.
              ADC1 = GPIO 36 (VP): check your board - any ADC1 pin (GPIO 32-39) works, ADC2 does not work with WiFi.
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int LED_PIN = 2;  const int LED_ON = HIGH;       // ESP32 dev boards: LED on GPIO 2

void setLed(bool on) {
  digitalWrite(LED_PIN, on ? LED_ON : !LED_ON);
  IoTZap.send("led", on ? 1 : 0);           // confirm the state to the app
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, !LED_ON);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);

  IoTZap.on("led", [](const String& v) { setLed(v.toInt() != 0); });
  IoTZap.onConnect([]() { setLed(digitalRead(LED_PIN) == LED_ON); });   // publish the state after (re)connecting

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
}
