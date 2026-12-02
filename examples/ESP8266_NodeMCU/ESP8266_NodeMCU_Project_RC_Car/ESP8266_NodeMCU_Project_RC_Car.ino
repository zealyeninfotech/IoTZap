/*
  IoT Zap - PROJECT: WiFi RC CAR     (ESP8266 NodeMCU / generic dev board)

  Direction pad to steer, slider for speed, switch for the headlight, speedometer + battery
  for feedback. Uses an L298N (or similar) dual motor driver, two motors, a battery pack.

  Wiring on ESP8266 NodeMCU / generic dev board (to change a pin, edit its const line below):
      IN1      D1 (GPIO 5)        L298N IN1
      IN2      D2 (GPIO 4)        L298N IN2
      IN3      D5 (GPIO 14)       L298N IN3
      IN4      D6 (GPIO 12)       L298N IN4
      ENA      D7 (GPIO 13)       L298N ENA (remove its jumper) - PWM speed, left motor
      ENB      D8 (GPIO 15)       L298N ENB (remove its jumper) - PWM speed, right motor
      LIGHT    D3 (GPIO 0)        headlight LED + resistor
      BAT_PIN  A0                 battery sense through a voltage divider (see Widget_Battery)
  Motors run from the battery pack, NOT from the ESP. Join all GNDs.
  Board note: D3 (GPIO 0), D4 (GPIO 2) and D8 (GPIO 15) are boot pins: do not hold them at the wrong level at power-up.
              A0 reads 0..3.2 V on NodeMCU boards (0..1 V on a bare ESP8266 chip).

  In the app: Parsing JSON.
    Pins:    drive / Text      speed / Number     lights / Boolean     battery / Number     kmh / Number
    Widgets: Direction pad -> drive (options: up,down,left,right,stop)
             Slider -> speed (0..100 %)       Switch -> lights
             Battery -> battery (alarm Low 20)   Speedometer -> kmh (0..10; estimated from the slider here)
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int IN1 = D1, IN2 = D2, IN3 = D5, IN4 = D6, ENA = D7, ENB = D8, LIGHT = D3, BAT_PIN = A0;

int speedPercent = 70;
String direction = "stop";
uint32_t lastTelemetry = 0;

void applyDrive() {
  int duty = (direction == "stop") ? 0 : map(speedPercent, 0, 100, 0, 255);
  bool fwd = direction == "up", back = direction == "down", left = direction == "left", right = direction == "right";
  digitalWrite(IN1, fwd || right);   digitalWrite(IN2, back || left);       // left motor
  digitalWrite(IN3, fwd || left);    digitalWrite(IN4, back || right);      // right motor
  analogWrite(ENA, duty);
  analogWrite(ENB, duty);
}

float batteryVolts() {
return analogRead(BAT_PIN) / 1023.0 * 3.2 * 3.2;                      // NodeMCU divider + external 1:3.2 (adjust!)
}

void setup() {
  Serial.begin(115200);
  int outs[] = {IN1, IN2, IN3, IN4, ENA, ENB, LIGHT};
  for (int p : outs) pinMode(p, OUTPUT);
analogWriteRange(255);
  applyDrive();

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);

  IoTZap.on("drive", [](const String& v) { direction = v; applyDrive(); });
  IoTZap.on("speed", [](const String& v) {
    speedPercent = constrain(v.toInt(), 0, 100);
    applyDrive();
    IoTZap.send("speed", speedPercent);
  });
  IoTZap.on("lights", [](const String& v) {
    digitalWrite(LIGHT, v.toInt() ? HIGH : LOW);
    IoTZap.send("lights", v.toInt() ? 1 : 0);
  });
  IoTZap.onConnect([]() { IoTZap.send("speed", speedPercent); });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();

  // Stop if the connection is lost while driving.
  if (!IoTZap.connected() && direction != "stop") { direction = "stop"; applyDrive(); }

  if (izEvery(lastTelemetry, 1000)) {
    float v = batteryVolts();
    IoTZap.set("battery", (int)constrain((v - 6.0) / (8.4 - 6.0) * 100.0, 0, 100));   // 2S LiPo: 6.0 .. 8.4 V
    IoTZap.set("kmh", direction == "stop" ? 0.0 : speedPercent * 0.08, 1);              // rough estimate: 8 km/h at 100 %
    IoTZap.publishData();
  }
}
