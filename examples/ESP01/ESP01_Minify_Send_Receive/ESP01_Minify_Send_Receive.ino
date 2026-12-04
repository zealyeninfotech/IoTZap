/*
  IoT Zap - Minify Send + Receive: LED switch and a reading sent every 5 seconds     (ESP-01 / ESP-01S (ESP8266))

  Uses IoTZapMinify.h. The LED switch works like Minify_Basic. Every 5 seconds the sketch also sends
  a number to the app. Here the number is made up, so no sensor is needed: replace it with your own
  reading (for example from a DHT22 or an analog sensor).
  Fill in your WiFi name, WiFi password and the project prefix (app: dashboard menu > Device setup info).

  In the app:
    Pins:     led / Boolean       temp / Number
    Widgets:  Switch -> pin "led", on value 1, off value 0
              Gauge (or Value display / Line chart) -> pin "temp"
    Project:  Parsing JSON, command format JSON (the defaults)

  Wiring on ESP-01 / ESP-01S (ESP8266) (to change a pin, edit its const line below):
      LED_PIN  GPIO 2             on-board LED
  Board note: ESP-01 only exposes GPIO 0 and GPIO 2 (and TX/RX). GPIO 0 must be HIGH and GPIO 2 HIGH at boot:
              keep relays / sensors from pulling them LOW while the board starts. No analog input on this module,
              so examples that need an ADC or more than two pins are not generated for it.
*/
#include <IoTZapMinify.h>

const int LED_PIN = 2;  const int LED_ON = LOW;   // ESP8266: LED is active LOW
const int LED_OFF = !LED_ON;

unsigned long lastSend = 0;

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

  // RECEIVE: the switch in the app
  if (iotzap.onMessageEquals("{\"led\":1}")) {
    digitalWrite(LED_PIN, LED_ON);
    iotzap.send("{\"led\":1}");
  }
  else if (iotzap.onMessageEquals("{\"led\":0}")) {
    digitalWrite(LED_PIN, LED_OFF);
    iotzap.send("{\"led\":0}");
  }

  // SEND: a number every 5 seconds (without waiting, so the switch stays responsive)
  if (millis() - lastSend >= 5000) {
    lastSend = millis();
    float temperature = 20 + random(0, 100) / 10.0;   // made-up value: replace with your sensor reading
    iotzap.send("temp", temperature);                 // sends {"temp":23.4}
    Serial.print("Sent temp = ");
    Serial.println(temperature);
  }
}
