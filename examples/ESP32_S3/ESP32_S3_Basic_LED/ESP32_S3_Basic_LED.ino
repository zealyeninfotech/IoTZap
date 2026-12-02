/*
  IoT Zap - Basic LED: control the on-board LED from the app     (ESP32-S3 (DevKitC-1))

  A switch turns the on-board LED on/off. The sketch reports the real LED state
  back, so the app's switch and LED widgets always show the truth - even when
  the command came from an automation or another phone.

  In the app:
    Pins:     led / Boolean          (one pin is used for both directions)
    Widgets:  Switch  -> pin "led", on value 1, off value 0
              LED     -> pin "led"

  Wiring on ESP32-S3 (DevKitC-1) (to change a pin, edit its const line below):
      LED_PIN  on-board LED       on-board LED
  Board note: The on-board LED is an RGB LED driven through LED_BUILTIN (GPIO 48 on DevKitC-1 v1.0, GPIO 38 on v1.1).
              GPIO 19/20 are USB, 26-37 may be used by flash / PSRAM. For Serial over the USB port choose
              Tools > USB CDC On Boot > Enabled.
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int LED_PIN = LED_BUILTIN;  const int LED_ON = HIGH;       // ESP32 dev boards: LED on GPIO 2

void setLed(bool on) {
  digitalWrite(LED_PIN, on ? LED_ON : !LED_ON);
  IoTZap.send("led", on ? 1 : 0);           // confirm the state to the app
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, !LED_ON);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);

  IoTZap.on("led", [](const String& v) { setLed(v.toInt() != 0); });
  IoTZap.onConnect([]() { setLed(digitalRead(LED_PIN) == LED_ON); });   // publish the state after (re)connecting

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
}
