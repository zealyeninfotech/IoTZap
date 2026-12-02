/*
  IoT Zap - Widget: STEPPER (+ / -)     (Wemos / LOLIN D1 mini ESP32)

  A thermostat: the stepper sets the target temperature in 0.5 degree steps; the sketch
  switches a heater relay with 0.5 degree hysteresis. The current target is sent back so
  the stepper shows the value that is really in use.

  Wiring on Wemos / LOLIN D1 mini ESP32 (to change a pin, edit its const line below):
      HEATER_PIN  GPIO 22            relay IN of the heater
  The temperature is simulated; replace readTemperature() with a DHT22 / DS18B20 reading.
  Board note: Pins D1=22, D2=21, D5=18, D6=19, D7=23, D8=5, D3=17, D4=16, D0=26 on the silkscreen.
              ADC1 = GPIO 36 (VP): check your board - any ADC1 pin (GPIO 32-39) works, ADC2 does not work with WiFi.

  In the app:
    Pins:    target / Number        temp / Number        heater / Boolean
    Widgets: Stepper -> pin target, Min 10, Max 35, Step 0.5, unit C
             Value display -> pin temp,   LED -> pin heater
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int HEATER_PIN = 22;

float target = 22.0;
bool heaterOn = false;
float simTemp = 21.0;                        // simulated room temperature
uint32_t lastTick = 0;

float readTemperature() {                    // replace with a real sensor
  simTemp += heaterOn ? 0.15 : -0.10;
  return simTemp;
}

void setup() {
  Serial.begin(115200);
  pinMode(HEATER_PIN, OUTPUT);
  digitalWrite(HEATER_PIN, LOW);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);

  IoTZap.on("target", [](const String& v) {
    target = constrain(v.toFloat(), 10.0f, 35.0f);
    IoTZap.send("target", target, 1);
  });
  IoTZap.onConnect([]() { IoTZap.send("target", target, 1); });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();

  if (izEvery(lastTick, 3000)) {
    float t = readTemperature();
    if (t < target - 0.5) heaterOn = true;
    else if (t > target + 0.5) heaterOn = false;
    digitalWrite(HEATER_PIN, heaterOn ? HIGH : LOW);

    IoTZap.set("temp", t, 1);
    IoTZap.set("heater", heaterOn ? 1 : 0);
    IoTZap.publishData();
  }
}
