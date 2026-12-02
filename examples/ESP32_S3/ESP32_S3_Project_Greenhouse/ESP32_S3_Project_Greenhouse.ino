/*
  IoT Zap - PROJECT: GREENHOUSE CONTROLLER     (ESP32-S3 (DevKitC-1))

  Automatic watering and ventilation with a manual override from the app.
    AUTO mode:   pump runs when the soil is drier than the target (max 20 s per watering, then a
                 5 minute rest); the fan runs when it is hotter than the limit.
    MANUAL mode: the two switches control the pump and the fan directly.
  Safety: the pump is always stopped after MAX_PUMP_MS, whatever the app says.

  Libraries: "DHT sensor library" (Adafruit) + "Adafruit Unified Sensor".

  Wiring on ESP32-S3 (DevKitC-1) (to change a pin, edit its const line below):
      DHT_PIN   GPIO 8             DHT22 DATA
      SOIL_PIN  GPIO 1             soil moisture sensor AO (capacitive)
      PUMP_PIN  GPIO 4             pump relay IN
      FAN_PIN   GPIO 5             fan relay IN
  Relay boards are usually active-LOW (RELAY_ON_LEVEL = LOW).
  Board note: The on-board LED is an RGB LED driven through LED_BUILTIN (GPIO 48 on DevKitC-1 v1.0, GPIO 38 on v1.1).
              GPIO 19/20 are USB, 26-37 may be used by flash / PSRAM. For Serial over the USB port choose
              Tools > USB CDC On Boot > Enabled.

  In the app: Parsing JSON.
    Pins:    temp, hum, soil (Numbers)      pump, fan (Boolean)      mode (Text)
             soilmin (Number)               fanmax (Number)
    Widgets: Value display -> temp, hum      Gauge -> soil (0..100 %, alarm Low 25)
             Switch -> pump, Switch -> fan   (they only act in manual mode)
             Selector -> mode, options: Automatic=auto / Manual=manual
             Stepper -> soilmin (10..80, step 5)  = "water when soil is below"
             Stepper -> fanmax (20..40, step 1)   = "fan on above this temperature"
             Line chart -> soil
*/
#include <IoTZap.h>
#include <DHT.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int DHT_PIN = 8, SOIL_PIN = 1, PUMP_PIN = 4, FAN_PIN = 5;
const int SOIL_DRY = 3200, SOIL_WET = 1400;        // raw ADC values: calibrate!
const int RELAY_ON_LEVEL = LOW;
const uint32_t MAX_PUMP_MS = 20000;
const uint32_t PUMP_REST_MS = 300000;

DHT dht(DHT_PIN, DHT22);

String mode = "auto";
int pump = 0, fan = 0;
float soilMin = 40;                          // % - water below this
float fanMax = 30;                           // C  - fan above this
float temp = NAN, hum = NAN, soil = NAN;
uint32_t pumpStartedAt = 0, pumpStoppedAt = 0, lastSense = 0;

void setPump(bool on) {
  if (on && !pump) pumpStartedAt = millis();
  if (!on && pump) pumpStoppedAt = millis();
  pump = on;
  digitalWrite(PUMP_PIN, on ? RELAY_ON_LEVEL : !RELAY_ON_LEVEL);
}

void setFan(bool on) {
  fan = on;
  digitalWrite(FAN_PIN, on ? RELAY_ON_LEVEL : !RELAY_ON_LEVEL);
}

void sendState() {
  IoTZap.set("pump", pump);
  IoTZap.set("fan", fan);
  IoTZap.set("mode", mode);
  IoTZap.set("soilmin", soilMin, 0);
  IoTZap.set("fanmax", fanMax, 0);
  IoTZap.publishData();
}

float readSoilPercent() {
  long sum = 0;
  for (int i = 0; i < 16; i++) sum += analogRead(SOIL_PIN);
  float raw = sum / 16.0;
  return constrain((raw - SOIL_DRY) * 100.0 / (SOIL_WET - SOIL_DRY), 0, 100);
}

void setup() {
  Serial.begin(115200);
  pinMode(PUMP_PIN, OUTPUT);
  pinMode(FAN_PIN, OUTPUT);
  setPump(false);
  setFan(false);
  pumpStoppedAt = millis() - PUMP_REST_MS;   // allow a watering right after power-up
  dht.begin();

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);

  IoTZap.on("mode", [](const String& v) { mode = (v == "manual") ? "manual" : "auto"; sendState(); });
  IoTZap.on("pump", [](const String& v) { if (mode == "manual") setPump(v.toInt() != 0); sendState(); });
  IoTZap.on("fan",  [](const String& v) { if (mode == "manual") setFan(v.toInt() != 0);  sendState(); });
  IoTZap.on("soilmin", [](const String& v) { soilMin = constrain(v.toFloat(), 10, 80); sendState(); });
  IoTZap.on("fanmax",  [](const String& v) { fanMax = constrain(v.toFloat(), 20, 40);  sendState(); });
  IoTZap.onConnect([]() { sendState(); });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();

  // safety: never let the pump run longer than MAX_PUMP_MS
  if (pump && millis() - pumpStartedAt > MAX_PUMP_MS) { setPump(false); sendState(); }

  if (izEvery(lastSense, 5000)) {
    temp = dht.readTemperature();
    hum = dht.readHumidity();
    soil = readSoilPercent();

    if (mode == "auto") {
      bool restDone = millis() - pumpStoppedAt > PUMP_REST_MS;
      if (!pump && soil < soilMin && restDone) setPump(true);
      if (pump && soil >= soilMin + 10) setPump(false);                 // wet enough: stop early
      if (!isnan(temp)) setFan(temp > fanMax);
    }

    if (!isnan(temp)) IoTZap.set("temp", temp, 1);
    if (!isnan(hum)) IoTZap.set("hum", hum, 0);
    IoTZap.set("soil", soil, 0);
    IoTZap.set("pump", pump);
    IoTZap.set("fan", fan);
    IoTZap.publishData();
  }
}
