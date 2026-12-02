/*
  IoT Zap - AUTOMATIONS that send a message to the device     (all ESP32 / ESP8266 boards)

  Automations run in the app (IF value / time THEN ...). Two kinds of action reach your board:
    1. "Send value to a pin"      -> arrives like a widget command: {"fan":1} on the command topic
                                     -> handled with IoTZap.on("fan", ...)
    2. "Send a custom message"    -> goes to a topic YOU choose, in JSON, key=value or plain text
                                     -> handled with IoTZap.subscribe("alerts", ...)

  This sketch handles both: it turns a fan on (type 1) and shows an alert text (type 2).

  In the app:
    Pins:    fan / Boolean, temp / Number
    Automation A: IF temp is greater than 30 THEN "Send value to a pin" fan = 1
    Automation B: IF temp is at most 25   THEN "Send value to a pin" fan = 0
    Automation C: IF temp is greater than 35 THEN "Send a custom message"
                  topic: alerts      format: Plain text       text: Too hot: {value} C at {time}
    Placeholders in the text: {value}  {pinkey}  {time}  {rule}
    (Custom message topics sit below the project prefix, like all other topics.)
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

// The output is the on-board LED, so no wiring is needed (IZ_LED_PIN / IZ_LED_ON come from IoTZap.h).
// For a relay or fan use your own pin instead and see the Widget examples of your board.

uint32_t lastSend = 0;

void setup() {
  Serial.begin(115200);
  pinMode(IZ_LED_PIN, OUTPUT);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);

  // Type 1: "send value to a pin"
  IoTZap.on("fan", [](const String& v) {
    digitalWrite(IZ_LED_PIN, v.toInt() ? IZ_LED_ON : !IZ_LED_ON);
    IoTZap.send("fan", v.toInt() ? 1 : 0);
  });

  // Type 2: custom message on <prefix>alerts - the body is exactly the text you typed in the automation
  IoTZap.subscribe("alerts", [](const String& topic, const String& body) {
    Serial.println("ALERT from the app: " + body);       // show it on an OLED, sound a buzzer ...
  });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
  if (izEvery(lastSend, 2000)) {
    float t = 28 + 10 * sin(millis() / 30000.0);         // simulated 18 .. 38 C
    IoTZap.send("temp", t, 1);
  }
}
