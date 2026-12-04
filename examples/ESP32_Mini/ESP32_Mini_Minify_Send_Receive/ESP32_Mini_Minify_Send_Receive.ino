/*
  IoT Zap - Minify Send + Receive: LED switch and a reading sent every 5 seconds     (Wemos / LOLIN D1 mini ESP32)

  Uses IoTZapMinify.h. The LED switch works like Minify_Basic. Every 5 seconds the sketch also sends
  a number to the app. Here the number is made up, so no sensor is needed: replace it with your own
  reading (for example from a DHT22 or an analog sensor).
  Fill in your WiFi name, WiFi password and the project prefix (app: dashboard menu > Device setup info).

  In the app:
    Pins:     led / Boolean       temp / Number
    Widgets:  Switch -> pin "led", on value 1, off value 0
              Gauge (or Value display / Line chart) -> pin "temp"
    Project:  Parsing JSON, command format JSON (the defaults)

  Wiring on Wemos / LOLIN D1 mini ESP32 (to change a pin, edit its const line below):
      LED_PIN  GPIO 2             on-board LED
  Board note: Pins D1=22, D2=21, D5=18, D6=19, D7=23, D8=5, D3=17, D4=16, D0=26 on the silkscreen.
              ADC1 = GPIO 36 (VP): check your board - any ADC1 pin (GPIO 32-39) works, ADC2 does not work with WiFi.
*/
#include <IoTZapMinify.h>

const int LED_PIN = 2;  const int LED_ON = HIGH;       // ESP32 dev boards: LED on GPIO 2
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
