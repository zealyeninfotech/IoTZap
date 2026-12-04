/*
  IoT Zap - Minify Basic: the simplest possible sketch, control the on-board LED     (ESP32-S3 (DevKitC-1))

  Uses IoTZapMinify.h: 3 lines to connect, 1 line to send, 1 line to receive.
  Fill in your WiFi name, WiFi password and the project prefix
  (app: dashboard menu > Device setup info, the part in front of /home/data).

  In the app:
    Pin:      led / Boolean
    Widget:   Switch -> pin "led", on value 1, off value 0
    Project:  Parsing JSON, command format JSON (the defaults)

  Wiring on ESP32-S3 (DevKitC-1) (to change a pin, edit its const line below):
      LED_PIN  on-board LED       on-board LED
  Board note: The on-board LED is an RGB LED driven through LED_BUILTIN (GPIO 48 on DevKitC-1 v1.0, GPIO 38 on v1.1).
              GPIO 19/20 are USB, 26-37 may be used by flash / PSRAM. For Serial over the USB port choose
              Tools > USB CDC On Boot > Enabled.
*/
#include <IoTZapMinify.h>

const int LED_PIN = LED_BUILTIN;  const int LED_ON = HIGH;       // ESP32 dev boards: LED on GPIO 2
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
