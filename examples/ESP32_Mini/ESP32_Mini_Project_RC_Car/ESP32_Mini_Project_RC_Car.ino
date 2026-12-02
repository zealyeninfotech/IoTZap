/*
  IoT Zap - PROJECT: WiFi RC CAR     (Wemos / LOLIN D1 mini ESP32)

  Direction pad to steer, slider for speed, switch for the headlight, speedometer + battery
  for feedback. Uses an L298N (or similar) dual motor driver, two motors, a battery pack.

  Wiring on Wemos / LOLIN D1 mini ESP32 (to change a pin, edit its const line below):
      IN1      GPIO 22            L298N IN1
      IN2      GPIO 21            L298N IN2
      IN3      GPIO 18            L298N IN3
      IN4      GPIO 19            L298N IN4
      ENA      GPIO 23            L298N ENA (remove its jumper) - PWM speed, left motor
      ENB      GPIO 5             L298N ENB (remove its jumper) - PWM speed, right motor
      LIGHT    GPIO 17            headlight LED + resistor
      BAT_PIN  GPIO 36            battery sense through a voltage divider (see Widget_Battery)
  Motors run from the battery pack, NOT from the ESP. Join all GNDs.
  Board note: Pins D1=22, D2=21, D5=18, D6=19, D7=23, D8=5, D3=17, D4=16, D0=26 on the silkscreen.
              ADC1 = GPIO 36 (VP): check your board - any ADC1 pin (GPIO 32-39) works, ADC2 does not work with WiFi.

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

const int IN1 = 22, IN2 = 21, IN3 = 18, IN4 = 19, ENA = 23, ENB = 5, LIGHT = 17, BAT_PIN = 36;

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
return analogReadMilliVolts(BAT_PIN) / 1000.0 * 2.0;                 // 100k + 100k divider
}

void setup() {
  Serial.begin(115200);
  int outs[] = {IN1, IN2, IN3, IN4, ENA, ENB, LIGHT};
  for (int p : outs) pinMode(p, OUTPUT);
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
