/*
  IoT Zap - PROJECT: SMART HOME NODE     (ESP32-S3 (DevKitC-1))

  One board that switches two lamps/appliances, reports room climate and a door contact.
  It also supports an optional auto-off timer so a forgotten lamp does not stay on.

  Libraries: "DHT sensor library" (Adafruit) + "Adafruit Unified Sensor".

  Wiring on ESP32-S3 (DevKitC-1) (to change a pin, edit its const line below):
      RELAY1_PIN  GPIO 4             relay 1 IN (lamp)
      RELAY2_PIN  GPIO 5             relay 2 IN (fan)
      DHT_PIN     GPIO 8             DHT22 DATA
      DOOR_PIN    GPIO 9             door reed switch to GND (closed = door shut)
  Relay boards are usually active-LOW (RELAY_ON_LEVEL = LOW).
  Board note: The on-board LED is an RGB LED driven through LED_BUILTIN (GPIO 48 on DevKitC-1 v1.0, GPIO 38 on v1.1).
              GPIO 19/20 are USB, 26-37 may be used by flash / PSRAM. For Serial over the USB port choose
              Tools > USB CDC On Boot > Enabled.

  In the app: Parsing JSON, command format JSON.
    Pins:    relay1 / Boolean     relay2 / Boolean     temp / Number (C)     hum / Number (%)
             door / Boolean       timer / Number (minutes)
    Widgets: Switch -> relay1        Switch -> relay2
             Gauge / Value display -> temp        Donut gauge -> hum (0..100)
             LED -> door (1 = open)               Stepper -> timer (0..60 min, step 5; 0 = no auto-off)
             Line chart -> temp, hum (multi-line)
    Automation idea: IF door equals 1 THEN notify "Door opened"
*/
#include <IoTZap.h>
#include <DHT.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int RELAY1_PIN = 4, RELAY2_PIN = 5, DHT_PIN = 8, DOOR_PIN = 9;
const int RELAY_ON_LEVEL = LOW;

DHT dht(DHT_PIN, DHT22);

int relay1 = 0, relay2 = 0, doorState = -1;
int timerMinutes = 0;                        // auto-off for relay1
uint32_t relay1OnAt = 0;
uint32_t lastClimate = 0;

void applyRelays() {
  digitalWrite(RELAY1_PIN, relay1 ? RELAY_ON_LEVEL : !RELAY_ON_LEVEL);
  digitalWrite(RELAY2_PIN, relay2 ? RELAY_ON_LEVEL : !RELAY_ON_LEVEL);
  IoTZap.set("relay1", relay1);
  IoTZap.set("relay2", relay2);
  IoTZap.publishData();
}

void sendAll() {
  IoTZap.set("timer", timerMinutes);
  IoTZap.set("door", doorState < 0 ? 0 : doorState);
  IoTZap.publishData();
  applyRelays();
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);
  pinMode(DOOR_PIN, INPUT_PULLUP);
  digitalWrite(RELAY1_PIN, !RELAY_ON_LEVEL);
  digitalWrite(RELAY2_PIN, !RELAY_ON_LEVEL);
  dht.begin();

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);

  IoTZap.on("relay1", [](const String& v) {
    relay1 = v.toInt() ? 1 : 0;
    if (relay1) relay1OnAt = millis();
    applyRelays();
  });
  IoTZap.on("relay2", [](const String& v) { relay2 = v.toInt() ? 1 : 0; applyRelays(); });
  IoTZap.on("timer", [](const String& v) {
    timerMinutes = constrain(v.toInt(), 0, 60);
    IoTZap.send("timer", timerMinutes);
  });
  IoTZap.onConnect([]() { sendAll(); });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();

  // door contact: send on change
  int door = digitalRead(DOOR_PIN) == HIGH ? 1 : 0;
  if (door != doorState) {
    doorState = door;
    IoTZap.send("door", door);
  }

  // auto-off timer for relay 1
  if (relay1 && timerMinutes > 0 && millis() - relay1OnAt > (uint32_t)timerMinutes * 60000UL) {
    relay1 = 0;
    applyRelays();
  }

  // climate every 10 s
  if (izEvery(lastClimate, 10000)) {
    float t = dht.readTemperature(), h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) {
      IoTZap.set("temp", t, 1);
      IoTZap.set("hum", h, 0);
      IoTZap.publishData();
    }
  }
  delay(10);
}
