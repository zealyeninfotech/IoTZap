/*
  IoT Zap - Widget: PUSH BUTTON     (ESP8266 NodeMCU / generic dev board)

  The button sends its On value (1) while your finger is down and its Off value (0)
  when you let go - perfect for a door buzzer, a horn, a garage-door pulse or "hold to run".

  This sketch does two things with one pin:
    - while pressed: the buzzer sounds (momentary)
    - a quick tap (shorter than 600 ms) also counts as a "click" and toggles the LED

  Wiring on ESP8266 NodeMCU / generic dev board (to change a pin, edit its const line below):
      BUZZER_PIN  D1 (GPIO 5)        active buzzer (+), the other leg to GND
      LED_PIN     on-board LED       on-board LED
  Board note: D3 (GPIO 0), D4 (GPIO 2) and D8 (GPIO 15) are boot pins: do not hold them at the wrong level at power-up.
              A0 reads 0..3.2 V on NodeMCU boards (0..1 V on a bare ESP8266 chip).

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

const int BUZZER_PIN = D1;  const int LED_PIN = LED_BUILTIN;  const int LED_ON = LOW;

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
