/*
  IoT Zap - PROJECT: WEATHER STATION     (ESP32-S3 (DevKitC-1))

  A DHT22 measures temperature and humidity; the sketch also works out the dew point and the
  heat index ("feels like"), keeps a daily min / max, and reports WiFi quality. Perfect for a
  dashboard with a thermometer, a donut gauge, a multi-line chart and a stats widget.

  Libraries: "DHT sensor library" (Adafruit) + "Adafruit Unified Sensor".
  Wiring on ESP32-S3 (DevKitC-1) (to change a pin, edit its const line below):
      DHT_PIN  GPIO 8             DHT22 DATA (VCC 3V3, GND)
  Board note: The on-board LED is an RGB LED driven through LED_BUILTIN (GPIO 48 on DevKitC-1 v1.0, GPIO 38 on v1.1).
              GPIO 19/20 are USB, 26-37 may be used by flash / PSRAM. For Serial over the USB port choose
              Tools > USB CDC On Boot > Enabled.

  In the app: Parsing JSON.
    Pins:    temp, hum, dew, feels, tmin, tmax, wifi   (all Number)
    Widgets: Thermometer -> temp (-10..50, alarms High 35 / Low 0)
             Donut gauge -> hum (0..100)
             Multi-line chart -> temp, extra keys: hum, dew
             Value + trend -> feels            Min/Max/Average -> temp
             Value display -> tmin, tmax       Progress bar -> wifi (0..100)
*/
#include <IoTZap.h>
#include <DHT.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int DHT_PIN = 8;

DHT dht(DHT_PIN, DHT22);
float tmin = 1000, tmax = -1000;
uint32_t lastSend = 0, dayStart = 0;

float dewPoint(float t, float rh) {          // Magnus formula
  const float a = 17.62, b = 243.12;
  float g = log(rh / 100.0) + (a * t) / (b + t);
  return b * g / (a - g);
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);
  IoTZap.begin();
}

void loop() {
  IoTZap.loop();

  if (millis() - dayStart > 24UL * 3600UL * 1000UL) {      // restart min / max every 24 h
    dayStart = millis();
    tmin = 1000;
    tmax = -1000;
  }

  if (izEvery(lastSend, 10000)) {
    float t = dht.readTemperature(), h = dht.readHumidity();
    if (isnan(t) || isnan(h)) { Serial.println("DHT read failed"); return; }
    if (t < tmin) tmin = t;
    if (t > tmax) tmax = t;

    IoTZap.set("temp", t, 1);
    IoTZap.set("hum", h, 0);
    IoTZap.set("dew", dewPoint(t, h), 1);
    IoTZap.set("feels", dht.computeHeatIndex(t, h, false), 1);   // false = Celsius
    IoTZap.set("tmin", tmin, 1);
    IoTZap.set("tmax", tmax, 1);
    IoTZap.set("wifi", IoTZap.wifiQuality());
    IoTZap.publishData();
  }
}
