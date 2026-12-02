/*
  IoT Zap - Widget: TANK LEVEL     (ESP32-S3 (DevKitC-1))

  Water-tank level with an HC-SR04 ultrasonic sensor mounted at the top, looking down.
      level % = (tank height - measured distance) / (tank height - dead zone) * 100

  Wiring on ESP32-S3 (DevKitC-1) (to change a pin, edit its const line below):
      TRIG_PIN  GPIO 12            HC-SR04 TRIG (sensor VCC 5 V, GND)
      ECHO_PIN  GPIO 13            HC-SR04 ECHO - through a 1k + 2k voltage divider, ECHO is 5 V!
  Board note: The on-board LED is an RGB LED driven through LED_BUILTIN (GPIO 48 on DevKitC-1 v1.0, GPIO 38 on v1.1).
              GPIO 19/20 are USB, 26-37 may be used by flash / PSRAM. For Serial over the USB port choose
              Tools > USB CDC On Boot > Enabled.

  In the app:
    Pins:    tank / Number (unit %)        dist / Number (unit cm)
    Widgets: Tank level -> pin tank, Min 0, Max 100
             (Optional) Value display -> pin dist
             Tip: Low alarm 15 on the tank widget shows LOW when the tank is nearly empty;
                  an automation "tank <= 15" can send you a notification.
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int TRIG_PIN = 12, ECHO_PIN = 13;

const float TANK_HEIGHT_CM = 100.0;          // sensor to the bottom of the tank
const float DEAD_ZONE_CM   = 20.0;           // the sensor cannot measure closer than this to its face (tank counts as full there)

uint32_t lastSend = 0;

// Distance in cm, or -1 when there is no echo.
float readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(3);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long us = pulseIn(ECHO_PIN, HIGH, 30000);     // 30 ms = about 5 m
  if (us == 0) return -1;
  return us * 0.0343 / 2.0;                              // speed of sound 343 m/s, there and back
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);
  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
  if (izEvery(lastSend, 5000)) {
    // take the median of 5 readings: ultrasonic sensors give the odd wrong value
    float r[5];
    for (int i = 0; i < 5; i++) { r[i] = readDistanceCm(); delay(60); }
    for (int i = 0; i < 4; i++) for (int j = i + 1; j < 5; j++) if (r[j] < r[i]) { float t = r[i]; r[i] = r[j]; r[j] = t; }
    float d = r[2];
    if (d < 0) { Serial.println("no echo - check wiring"); return; }

    float level = (TANK_HEIGHT_CM - d) / (TANK_HEIGHT_CM - DEAD_ZONE_CM) * 100.0;
    level = constrain(level, 0, 100);
    IoTZap.set("tank", level, 0);
    IoTZap.set("dist", d, 1);
    IoTZap.publishData();
  }
}
