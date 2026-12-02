/*
  IoT Zap - Command format: VALUE ONLY     (all ESP32 / ESP8266 boards)

  Project > Command format: Value only -> the widget sends just the value, to its OWN topic:
      iz/<you>/<project>/home/cmd/relay1   ->  1
      iz/<you>/<project>/home/cmd/speed    ->  60
  The last part of the topic is the pin's "Sub-topic" (or the pin key when no sub-topic is set).
  The library subscribes to  home/cmd/#  for you and calls  IoTZap.on("<last part>", ...).

  In the app:
    Command format: Value only
    Pins:    relay1 / Boolean (no sub-topic)       speed / Number (no sub-topic)
    Widgets: Switch -> relay1        Slider -> speed
    (If you give the pin a sub-topic such as "lamp", use IoTZap.on("lamp", ...) instead.)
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
  IoTZap.setCommandFormat(IZ_CMD_VALUE_ONLY);    // subscribes to home/cmd/#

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
