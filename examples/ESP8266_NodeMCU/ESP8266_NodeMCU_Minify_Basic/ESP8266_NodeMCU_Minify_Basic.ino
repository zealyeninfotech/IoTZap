/*
  IoT Zap - Minify Basic: the simplest possible sketch, control the on-board LED     (ESP8266 NodeMCU / generic dev board)

  Uses IoTZapMinify.h: 3 lines to connect, 1 line to send, 1 line to receive.
  Fill in your WiFi name, WiFi password and the project prefix
  (app: dashboard menu > Device setup info, the part in front of /home/data).

  In the app:
    Pin:      led / Boolean
    Widget:   Switch -> pin "led", on value 1, off value 0
    Project:  Parsing JSON, command format JSON (the defaults)

  Wiring on ESP8266 NodeMCU / generic dev board (to change a pin, edit its const line below):
      LED_PIN  on-board LED       on-board LED
  Board note: D3 (GPIO 0), D4 (GPIO 2) and D8 (GPIO 15) are boot pins: do not hold them at the wrong level at power-up.
              A0 reads 0..3.2 V on NodeMCU boards (0..1 V on a bare ESP8266 chip).
*/
#include <IoTZapMinify.h>

const int LED_PIN = LED_BUILTIN;  const int LED_ON = LOW;   // ESP8266: LED is active LOW
const int LED_OFF = !LED_ON;

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LED_OFF);

  wifi("YOUR_WIFI_SSID", "YOUR_WIFI_PASSWORD");
  iotzap.mqtt("broker.emqx.io", "1883");
  iotzap.connect("iz/YOUR_USER_ID/YOUR_PROJECT_ID");
}

void loop() {
  iotzap.loop();                                  // keeps MQTT alive and checks for new messages

  // Print every message from the app, for example {"led":1}
  String message = iotzap.onMessage();
  if (message != "") {
    Serial.println(message);
  }

  // Do something when the message is exactly this text
  if (iotzap.onMessageEquals("{\"led\":1}")) {
    digitalWrite(LED_PIN, LED_ON);
    iotzap.send("{\"led\":1}");                   // tell the app the LED is on
  }
  else if (iotzap.onMessageEquals("{\"led\":0}")) {
    digitalWrite(LED_PIN, LED_OFF);
    iotzap.send("{\"led\":0}");                   // tell the app the LED is off
  }
}
