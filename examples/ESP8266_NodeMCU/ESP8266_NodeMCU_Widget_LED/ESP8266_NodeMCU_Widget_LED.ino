/*
  IoT Zap - Widget: LED (status light)     (ESP8266 NodeMCU / generic dev board)

  The LED widget shows an on/off state. Here it mirrors a door (reed) switch and a
  PIR motion sensor. A state is sent the moment it changes, plus every 60 s as a heartbeat.

  Wiring on ESP8266 NodeMCU / generic dev board (to change a pin, edit its const line below):
      DOOR_PIN  D5 (GPIO 14)       reed switch to GND (closed = door shut)
      PIR_PIN   D6 (GPIO 12)       PIR sensor OUT (VCC 5 V, GND)
  Board note: D3 (GPIO 0), D4 (GPIO 2) and D8 (GPIO 15) are boot pins: do not hold them at the wrong level at power-up.
              A0 reads 0..3.2 V on NodeMCU boards (0..1 V on a bare ESP8266 chip).

  In the app:
    Pins:    door / Boolean       motion / Boolean
    Widgets: LED -> pin door (on value 1 = door OPEN)      LED -> pin motion
             Tip: set an alarm colour or an automation "door equals 1 -> notify".
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int DOOR_PIN = D5, PIR_PIN = D6;

int lastDoor = -1, lastMotion = -1;
uint32_t lastBeat = 0;

void sendStates() {
  IoTZap.set("door", lastDoor);
  IoTZap.set("motion", lastMotion);
  IoTZap.publishData();
}

void setup() {
  Serial.begin(115200);
  pinMode(DOOR_PIN, INPUT_PULLUP);           // reed switch to GND: LOW = closed
  pinMode(PIR_PIN, INPUT);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);
  IoTZap.onConnect([]() { sendStates(); });
  IoTZap.begin();
}

void loop() {
  IoTZap.loop();

  int door = digitalRead(DOOR_PIN) == HIGH ? 1 : 0;      // 1 = open (switch released)
  int motion = digitalRead(PIR_PIN) == HIGH ? 1 : 0;
  bool changed = (door != lastDoor) || (motion != lastMotion);
  lastDoor = door;
  lastMotion = motion;

  if (changed || izEvery(lastBeat, 60000)) {
    if (changed) lastBeat = millis();
    sendStates();
  }
  delay(20);                                 // simple debounce
}
