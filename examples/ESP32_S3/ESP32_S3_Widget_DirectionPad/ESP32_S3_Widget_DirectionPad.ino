/*
  IoT Zap - Widget: DIRECTION PAD     (ESP32-S3 (DevKitC-1))

  Drives a two-motor robot car through an L298N / L9110 / TB6612 driver.
  The pad sends the command while a button is held ("up") and "stop" when it is released.
  A safety check stops the car if the broker connection is lost while it is moving.

  Wiring on ESP32-S3 (DevKitC-1) (to change a pin, edit its const line below):
      IN1  GPIO 4             L298N IN1
      IN2  GPIO 5             L298N IN2
      IN3  GPIO 6             L298N IN3
      IN4  GPIO 7             L298N IN4
  ENA / ENB jumpered to 5 V = full speed. Motors run from their own battery; join all GNDs.
  Board note: The on-board LED is an RGB LED driven through LED_BUILTIN (GPIO 48 on DevKitC-1 v1.0, GPIO 38 on v1.1).
              GPIO 19/20 are USB, 26-37 may be used by flash / PSRAM. For Serial over the USB port choose
              Tools > USB CDC On Boot > Enabled.

  In the app:
    Pin:     drive / Text
    Widget:  Direction pad -> pin drive, Options: up,down,left,right,stop
             (the five words are what the pad sends; the 5th is the "released" command)
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int IN1 = 4, IN2 = 5, IN3 = 6, IN4 = 7;

const uint32_t SAFETY_MS = 1500;             // while moving, stop this long after the broker connection is lost
uint32_t lastCmd = 0;
bool moving = false;

void motors(int l1, int l2, int r1, int r2) {
  digitalWrite(IN1, l1); digitalWrite(IN2, l2);
  digitalWrite(IN3, r1); digitalWrite(IN4, r2);
}

void drive(const String& cmd) {
  if (cmd == "up")         motors(HIGH, LOW, HIGH, LOW);      // both forward
  else if (cmd == "down")  motors(LOW, HIGH, LOW, HIGH);      // both backward
  else if (cmd == "left")  motors(LOW, HIGH, HIGH, LOW);      // spin left
  else if (cmd == "right") motors(HIGH, LOW, LOW, HIGH);      // spin right
  else                     motors(LOW, LOW, LOW, LOW);        // stop
  moving = (cmd != "stop");
  lastCmd = millis();
}

void setup() {
  Serial.begin(115200);
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  motors(LOW, LOW, LOW, LOW);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);

  IoTZap.on("drive", [](const String& v) { drive(v); });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
  if (moving && millis() - lastCmd > SAFETY_MS && !IoTZap.connected()) drive("stop");   // link lost: stop
}
