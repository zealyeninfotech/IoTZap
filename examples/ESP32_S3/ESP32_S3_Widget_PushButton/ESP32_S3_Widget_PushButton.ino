/*
  IoT Zap - Widget: PUSH BUTTON     (ESP32-S3 (DevKitC-1))

  The button sends its On value (1) while your finger is down and its Off value (0)
  when you let go - perfect for a door buzzer, a horn, a garage-door pulse or "hold to run".

  This sketch does two things with one pin:
    - while pressed: the buzzer sounds (momentary)
    - a quick tap (shorter than 600 ms) also counts as a "click" and toggles the LED

  Wiring on ESP32-S3 (DevKitC-1) (to change a pin, edit its const line below):
      BUZZER_PIN  GPIO 4             active buzzer (+), the other leg to GND
      LED_PIN     on-board LED       on-board LED
  Board note: The on-board LED is an RGB LED driven through LED_BUILTIN (GPIO 48 on DevKitC-1 v1.0, GPIO 38 on v1.1).
              GPIO 19/20 are USB, 26-37 may be used by flash / PSRAM. For Serial over the USB port choose
              Tools > USB CDC On Boot > Enabled.

  In the app:
    Pins:    horn / Boolean
             ledstate / Boolean
    Widgets: Push button -> pin horn, On value 1, Off value 0
             LED         -> pin ledstate
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int BUZZER_PIN = 4;  const int LED_PIN = LED_BUILTIN;            const int LED_ON = HIGH;

uint32_t pressedAt = 0;
bool ledState = false;

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, !LED_ON);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);

  IoTZap.on("horn", [](const String& v) {
    if (v.toInt()) {                                   // finger down
      pressedAt = millis();
      digitalWrite(BUZZER_PIN, HIGH);
    } else {                                           // finger up
      digitalWrite(BUZZER_PIN, LOW);
      if (millis() - pressedAt < 600) {                // it was a short tap: toggle the LED
        ledState = !ledState;
        digitalWrite(LED_PIN, ledState ? LED_ON : !LED_ON);
        IoTZap.send("ledstate", ledState ? 1 : 0);
      }
    }
  });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
}
