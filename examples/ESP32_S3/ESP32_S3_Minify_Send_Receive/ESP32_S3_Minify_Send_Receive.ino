/*
  IoT Zap - Minify Send + Receive: LED switch and a reading sent every 5 seconds     (ESP32-S3 (DevKitC-1))

  Uses IoTZapMinify.h. The LED switch works like Minify_Basic. Every 5 seconds the sketch also sends
  a number to the app. Here the number is made up, so no sensor is needed: replace it with your own
  reading (for example from a DHT22 or an analog sensor).
  Fill in your WiFi name, WiFi password and the project prefix (app: dashboard menu > Device setup info).

  In the app:
    Pins:     led / Boolean       temp / Number
    Widgets:  Switch -> pin "led", on value 1, off value 0
              Gauge (or Value display / Line chart) -> pin "temp"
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
