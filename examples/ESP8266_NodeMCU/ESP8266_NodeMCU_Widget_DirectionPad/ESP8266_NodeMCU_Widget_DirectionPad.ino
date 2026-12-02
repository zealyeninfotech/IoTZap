/*
  IoT Zap - Widget: DIRECTION PAD     (ESP8266 NodeMCU / generic dev board)

  Drives a two-motor robot car through an L298N / L9110 / TB6612 driver.
  The pad sends the command while a button is held ("up") and "stop" when it is released.
  A safety check stops the car if the broker connection is lost while it is moving.

  Wiring on ESP8266 NodeMCU / generic dev board (to change a pin, edit its const line below):
      IN1  D1 (GPIO 5)        L298N IN1
      IN2  D2 (GPIO 4)        L298N IN2
      IN3  D5 (GPIO 14)       L298N IN3
      IN4  D6 (GPIO 12)       L298N IN4
  ENA / ENB jumpered to 5 V = full speed. Motors run from their own battery; join all GNDs.
  Board note: D3 (GPIO 0), D4 (GPIO 2) and D8 (GPIO 15) are boot pins: do not hold them at the wrong level at power-up.
              A0 reads 0..3.2 V on NodeMCU boards (0..1 V on a bare ESP8266 chip).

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

const int IN1 = D1, IN2 = D2, IN3 = D5, IN4 = D6;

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
