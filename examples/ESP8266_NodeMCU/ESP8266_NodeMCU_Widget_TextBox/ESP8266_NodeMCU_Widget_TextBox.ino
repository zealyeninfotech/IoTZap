/*
  IoT Zap - Widget: TEXT BOX     (ESP8266 NodeMCU / generic dev board)

  The text box sends whatever you type. This sketch treats it as a tiny command line:
      led on / led off      -> on-board LED
      say <text>            -> remembered as the "message" (e.g. for an LCD or OLED)
      uptime                -> replies with the uptime
  Anything else is answered with "unknown". The answer is written back to the same pin,
  and the text box shows the last text that arrived on it.

  To show the text on a display, put your LCD / OLED code in showOnDisplay().

  In the app:
    Pin:     console / Text
    Widget:  Text box -> pin console       (add a "Value display" widget on the same pin to read the replies)

  Wiring on ESP8266 NodeMCU / generic dev board (to change a pin, edit its const line below):
      LED_PIN  on-board LED       on-board LED
  Board note: D3 (GPIO 0), D4 (GPIO 2) and D8 (GPIO 15) are boot pins: do not hold them at the wrong level at power-up.
              A0 reads 0..3.2 V on NodeMCU boards (0..1 V on a bare ESP8266 chip).
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int LED_PIN = LED_BUILTIN;  const int LED_ON = LOW;

String message = "";

void showOnDisplay(const String& text) {
  Serial.println("DISPLAY: " + text);           // replace with lcd.print(text) / display.println(text) ...
}

void handleText(String text) {
  text.trim();
  String lower = text;
  lower.toLowerCase();
  String reply;

  if (lower == "led on")  { digitalWrite(LED_PIN, LED_ON);  reply = "LED is on"; }
  else if (lower == "led off") { digitalWrite(LED_PIN, !LED_ON); reply = "LED is off"; }
  else if (lower.startsWith("say ")) { message = text.substring(4); showOnDisplay(message); reply = "showing: " + message; }
  else if (lower == "uptime") { reply = "up " + String(millis() / 1000) + " s"; }
  else reply = "unknown: " + text;

  IoTZap.send("console", reply);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, !LED_ON);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);

  IoTZap.on("console", [](const String& v) {
    // Our own replies come back on the data topic, not the command topic, so no loop is possible here.
    handleText(v);
  });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
}
