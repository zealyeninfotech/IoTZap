/*
  IoT Zap - Widget: SELECTOR (drop-down)     (ESP32-S3 (DevKitC-1))

  Picks an operating mode. Each option has a label (what you see) and a value (what is sent).
  Here a fan has four speeds and the sketch also accepts a text mode ("auto").

  Wiring on ESP32-S3 (DevKitC-1) (to change a pin, edit its const line below):
      FAN_PIN  GPIO 4             fan MOSFET PWM input
  Board note: The on-board LED is an RGB LED driven through LED_BUILTIN (GPIO 48 on DevKitC-1 v1.0, GPIO 38 on v1.1).
              GPIO 19/20 are USB, 26-37 may be used by flash / PSRAM. For Serial over the USB port choose
              Tools > USB CDC On Boot > Enabled.

  In the app:
    Pin:     mode / Text
    Widget:  Selector -> pin mode, Options (one per line, "Label=value"):
                 Off=off
                 Low=low
                 Medium=medium
                 High=high
                 Automatic=auto
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int FAN_PIN = 4;

String mode = "off";
uint32_t lastTick = 0;

void applyMode(const String& m) {
  mode = m;
  int duty = 0;
  if (m == "low") duty = 90;
  else if (m == "medium") duty = 170;
  else if (m == "high") duty = 255;
  if (m != "auto") analogWrite(FAN_PIN, duty);
  IoTZap.send("mode", mode);                           // the selector shows the label of this value
}

void setup() {
  Serial.begin(115200);
  pinMode(FAN_PIN, OUTPUT);
  analogWrite(FAN_PIN, 0);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);

  IoTZap.on("mode", [](const String& v) { applyMode(v); });
  IoTZap.onConnect([]() { IoTZap.send("mode", mode); });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();

  // "auto" mode: speed follows a (simulated) temperature
  if (mode == "auto" && izEvery(lastTick, 2000)) {
    float t = 20 + 10 * sin(millis() / 20000.0);
    analogWrite(FAN_PIN, (int)constrain((t - 20) * 25, 0, 255));
  }
}
