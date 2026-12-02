/*
  IoT Zap - Widget: LED (status light)     (ESP32-S3 (DevKitC-1))

  The LED widget shows an on/off state. Here it mirrors a door (reed) switch and a
  PIR motion sensor. A state is sent the moment it changes, plus every 60 s as a heartbeat.

  Wiring on ESP32-S3 (DevKitC-1) (to change a pin, edit its const line below):
      DOOR_PIN  GPIO 9             reed switch to GND (closed = door shut)
      PIR_PIN   GPIO 10            PIR sensor OUT (VCC 5 V, GND)
  Board note: The on-board LED is an RGB LED driven through LED_BUILTIN (GPIO 48 on DevKitC-1 v1.0, GPIO 38 on v1.1).
              GPIO 19/20 are USB, 26-37 may be used by flash / PSRAM. For Serial over the USB port choose
              Tools > USB CDC On Boot > Enabled.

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

const int DOOR_PIN = 9, PIR_PIN = 10;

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
