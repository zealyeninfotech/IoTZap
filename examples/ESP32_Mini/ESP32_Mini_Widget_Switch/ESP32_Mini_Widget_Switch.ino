/*
  IoT Zap - Widget: SWITCH     (Wemos / LOLIN D1 mini ESP32)

  Controls a relay module. The relay state is sent back so the switch follows
  reality (and survives a reboot of the phone or the board).

  Wiring on Wemos / LOLIN D1 mini ESP32 (to change a pin, edit its const line below):
      RELAY_PIN  GPIO 22            relay module IN (relay VCC 5 V, common GND)
  Most relay boards switch ON with a LOW signal - change RELAY_ON_LEVEL if yours is the other way.
  Board note: Pins D1=22, D2=21, D5=18, D6=19, D7=23, D8=5, D3=17, D4=16, D0=26 on the silkscreen.
              ADC1 = GPIO 36 (VP): check your board - any ADC1 pin (GPIO 32-39) works, ADC2 does not work with WiFi.

  In the app:
    Pin:     relay1 / Boolean
    Widget:  Switch -> pin relay1, On value 1, Off value 0
    (Optional) a second widget "LED" on the same pin shows the confirmed state.
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int RELAY_PIN = 22;
const int RELAY_ON_LEVEL = LOW;             // LOW for active-low relay boards, HIGH for the others

bool relayOn = false;

void applyRelay(bool on) {
  relayOn = on;
  digitalWrite(RELAY_PIN, on ? RELAY_ON_LEVEL : !RELAY_ON_LEVEL);
  IoTZap.send("relay1", on ? 1 : 0);
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, !RELAY_ON_LEVEL);          // start OFF

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);

  IoTZap.on("relay1", [](const String& v) { applyRelay(v.toInt() != 0); });
  IoTZap.onConnect([]() { IoTZap.send("relay1", relayOn ? 1 : 0); });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
}
