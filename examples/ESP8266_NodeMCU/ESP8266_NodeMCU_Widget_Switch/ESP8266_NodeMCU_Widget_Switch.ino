/*
  IoT Zap - Widget: SWITCH     (ESP8266 NodeMCU / generic dev board)

  Controls a relay module. The relay state is sent back so the switch follows
  reality (and survives a reboot of the phone or the board).

  Wiring on ESP8266 NodeMCU / generic dev board (to change a pin, edit its const line below):
      RELAY_PIN  D1 (GPIO 5)        relay module IN (relay VCC 5 V, common GND)
  Most relay boards switch ON with a LOW signal - change RELAY_ON_LEVEL if yours is the other way.
  Board note: D3 (GPIO 0), D4 (GPIO 2) and D8 (GPIO 15) are boot pins: do not hold them at the wrong level at power-up.
              A0 reads 0..3.2 V on NodeMCU boards (0..1 V on a bare ESP8266 chip).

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

const int RELAY_PIN = D1;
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
