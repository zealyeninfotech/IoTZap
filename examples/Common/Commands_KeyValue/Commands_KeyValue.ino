/*
  IoT Zap - Command format: KEY=VALUE     (all ESP32 / ESP8266 boards)

  Project > Command format: Key=Value  -> the widgets send text like  relay1=1  or  speed=60
  to the command topic. The library splits it and calls the same handlers as for JSON, so your
  sketch code does not change - only setCommandFormat() does.

  In the app:
    Command format: Key=Value
    Pins:    relay1 / Boolean       speed / Number
    Widgets: Switch -> relay1        Slider -> speed (0..100)
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

// The output is the on-board LED, so no wiring is needed (IZ_LED_PIN / IZ_LED_ON come from IoTZap.h).
// For a relay or fan use your own pin instead and see the Widget examples of your board.

void setup() {
  Serial.begin(115200);
  pinMode(IZ_LED_PIN, OUTPUT);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);
  IoTZap.setCommandFormat(IZ_CMD_KEYVALUE);  // app sends  relay1=1

  IoTZap.on("relay1", [](const String& v) {
    digitalWrite(IZ_LED_PIN, v.toInt() ? IZ_LED_ON : !IZ_LED_ON);
    Serial.println(v.toInt() ? "relay ON" : "relay OFF");
  });
  IoTZap.on("speed", [](const String& v) { Serial.println("speed = " + v); });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
}
