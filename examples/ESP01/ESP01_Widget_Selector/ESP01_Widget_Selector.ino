/*
  IoT Zap - Widget: SELECTOR (drop-down)     (ESP-01 / ESP-01S (ESP8266))

  Picks an operating mode. Each option has a label (what you see) and a value (what is sent).
  Here a fan has four speeds and the sketch also accepts a text mode ("auto").

  Wiring on ESP-01 / ESP-01S (ESP8266) (to change a pin, edit its const line below):
      FAN_PIN  GPIO 0             fan MOSFET PWM input
  Board note: ESP-01 only exposes GPIO 0 and GPIO 2 (and TX/RX). GPIO 0 must be HIGH and GPIO 2 HIGH at boot:
              keep relays / sensors from pulling them LOW while the board starts. No analog input on this module,
              so examples that need an ADC or more than two pins are not generated for it.

  In the app:
    Pin:     mode / Text
    Widget:  Selector -> pin mode, Options (one per line, "Label=value"):
                 Off=off
                 Low=low
                 Medium=medium
                 High=high
                 Automatic=auto
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int FAN_PIN = 0;

String mode = "off";
uint32_t lastTick = 0;

void applyMode(const String& m) {
  mode = m;
  int duty = 0;
  if (m == "low") duty = 90;
  else if (m == "medium") duty = 170;
  else if (m == "high") duty = 255;
  if (m != "auto") analogWrite(FAN_PIN, duty);
  IoTZap.send("mode", mode);                           // the selector shows the label of this value
}

void setup() {
  Serial.begin(115200);
  pinMode(FAN_PIN, OUTPUT);
analogWriteRange(255);
  analogWrite(FAN_PIN, 0);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);

  IoTZap.on("mode", [](const String& v) { applyMode(v); });
  IoTZap.onConnect([]() { IoTZap.send("mode", mode); });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();

  // "auto" mode: speed follows a (simulated) temperature
  if (mode == "auto" && izEvery(lastTick, 2000)) {
    float t = 20 + 10 * sin(millis() / 20000.0);
    analogWrite(FAN_PIN, (int)constrain((t - 20) * 25, 0, 255));
  }
}
