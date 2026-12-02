/*
  IoT Zap - PROJECT: WiFi RC CAR     (ESP32-S3 (DevKitC-1))

  Direction pad to steer, slider for speed, switch for the headlight, speedometer + battery
  for feedback. Uses an L298N (or similar) dual motor driver, two motors, a battery pack.

  Wiring on ESP32-S3 (DevKitC-1) (to change a pin, edit its const line below):
      IN1      GPIO 4             L298N IN1
      IN2      GPIO 5             L298N IN2
      IN3      GPIO 6             L298N IN3
      IN4      GPIO 7             L298N IN4
      ENA      GPIO 15            L298N ENA (remove its jumper) - PWM speed, left motor
      ENB      GPIO 16            L298N ENB (remove its jumper) - PWM speed, right motor
      LIGHT    GPIO 17            headlight LED + resistor
      BAT_PIN  GPIO 1             battery sense through a voltage divider (see Widget_Battery)
  Motors run from the battery pack, NOT from the ESP. Join all GNDs.
  Board note: The on-board LED is an RGB LED driven through LED_BUILTIN (GPIO 48 on DevKitC-1 v1.0, GPIO 38 on v1.1).
              GPIO 19/20 are USB, 26-37 may be used by flash / PSRAM. For Serial over the USB port choose
              Tools > USB CDC On Boot > Enabled.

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

const int IN1 = 4, IN2 = 5, IN3 = 6, IN4 = 7, ENA = 15, ENB = 16, LIGHT = 17, BAT_PIN = 1;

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
