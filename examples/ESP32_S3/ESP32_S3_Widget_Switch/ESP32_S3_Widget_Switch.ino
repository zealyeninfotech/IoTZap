/*
  IoT Zap - Widget: SWITCH     (ESP32-S3 (DevKitC-1))

  Controls a relay module. The relay state is sent back so the switch follows
  reality (and survives a reboot of the phone or the board).

  Wiring on ESP32-S3 (DevKitC-1) (to change a pin, edit its const line below):
      RELAY_PIN  GPIO 4             relay module IN (relay VCC 5 V, common GND)
  Most relay boards switch ON with a LOW signal - change RELAY_ON_LEVEL if yours is the other way.
  Board note: The on-board LED is an RGB LED driven through LED_BUILTIN (GPIO 48 on DevKitC-1 v1.0, GPIO 38 on v1.1).
              GPIO 19/20 are USB, 26-37 may be used by flash / PSRAM. For Serial over the USB port choose
              Tools > USB CDC On Boot > Enabled.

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

const int RELAY_PIN = 4;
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
