/*
  IoT Zap - Basic 03: send AND receive in one sketch     (all ESP32 / ESP8266 boards)

  A switch turns the on-board LED on/off. The sketch reports the real LED state
  back, so the app's switch and LED widgets always show the truth - even when
  the command came from an automation or another phone.

  In the app:
    Pins:     led / Boolean          (one pin is used for both directions)
    Widgets:  Switch  -> pin "led", on value 1, off value 0
              LED     -> pin "led"
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int LED_PIN = IZ_LED_PIN;   // on-board LED, picked for your board by IoTZap.h
const int LED_ON  = IZ_LED_ON;    // level that switches it on (LOW on most ESP8266 / SuperMini boards)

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
