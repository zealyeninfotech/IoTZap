/*
  IoT Zap - Widget: KNOB     (ESP32-S3 (DevKitC-1))

  A rotary knob sets a fan / motor speed in percent. Speeds below 15 % are too weak to
  start most small fans, so the sketch gives a short "kick" before settling on the speed.

  Wiring on ESP32-S3 (DevKitC-1) (to change a pin, edit its const line below):
      FAN_PIN  GPIO 4             MOSFET / motor-driver PWM input (share GND)
  Board note: The on-board LED is an RGB LED driven through LED_BUILTIN (GPIO 48 on DevKitC-1 v1.0, GPIO 38 on v1.1).
              GPIO 19/20 are USB, 26-37 may be used by flash / PSRAM. For Serial over the USB port choose
              Tools > USB CDC On Boot > Enabled.

  In the app:
    Pin:     fan / Number
    Widget:  Knob -> pin fan, Min 0, Max 100, unit %
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int FAN_PIN = 4;

int currentSpeed = 0;

void setFan(int percent) {
  percent = constrain(percent, 0, 100);
  if (currentSpeed == 0 && percent > 0 && percent < 40) {   // starting from standstill: kick first
    analogWrite(FAN_PIN, 255);
    delay(250);
  }
  analogWrite(FAN_PIN, map(percent, 0, 100, 0, 255));
  currentSpeed = percent;
  IoTZap.send("fan", percent);
}

void setup() {
  Serial.begin(115200);
  pinMode(FAN_PIN, OUTPUT);
  analogWrite(FAN_PIN, 0);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);

  IoTZap.on("fan", [](const String& v) { setFan(v.toInt()); });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
}
