/*
  IoT Zap - Widget: SWITCH     (ESP-01 / ESP-01S (ESP8266))

  Controls a relay module. The relay state is sent back so the switch follows
  reality (and survives a reboot of the phone or the board).

  Wiring on ESP-01 / ESP-01S (ESP8266) (to change a pin, edit its const line below):
      RELAY_PIN  GPIO 0             relay module IN (relay VCC 5 V, common GND)
  Most relay boards switch ON with a LOW signal - change RELAY_ON_LEVEL if yours is the other way.
  Board note: ESP-01 only exposes GPIO 0 and GPIO 2 (and TX/RX). GPIO 0 must be HIGH and GPIO 2 HIGH at boot:
              keep relays / sensors from pulling them LOW while the board starts. No analog input on this module,
              so examples that need an ADC or more than two pins are not generated for it.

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

const int RELAY_PIN = 0;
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
