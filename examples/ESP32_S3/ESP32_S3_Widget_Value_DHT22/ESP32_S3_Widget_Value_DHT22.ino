/*
  IoT Zap - Widget: VALUE DISPLAY (temperature + humidity from a DHT22)     (ESP32-S3 (DevKitC-1))

  Libraries (Library Manager): "DHT sensor library" by Adafruit  (+ "Adafruit Unified Sensor")
  Works the same with a DHT11: change DHTTYPE.

  Wiring on ESP32-S3 (DevKitC-1) (to change a pin, edit its const line below):
      DHT_PIN  GPIO 8             DHT22 DATA (VCC 3V3, GND; a 10k pull-up to VCC is recommended)
  Board note: The on-board LED is an RGB LED driven through LED_BUILTIN (GPIO 48 on DevKitC-1 v1.0, GPIO 38 on v1.1).
              GPIO 19/20 are USB, 26-37 may be used by flash / PSRAM. For Serial over the USB port choose
              Tools > USB CDC On Boot > Enabled.

  In the app:
    Pins:    temp / Number  (unit C)      hum / Number  (unit %)
    Widgets: Value display -> pin temp    Value display -> pin hum
*/
#include <IoTZap.h>
#include <DHT.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int DHT_PIN = 8;
#define DHTTYPE DHT22                        // DHT11 or DHT22

DHT dht(DHT_PIN, DHTTYPE);
uint32_t lastSend = 0;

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

  if (izEvery(lastSend, 5000)) {             // the DHT22 can be read at most every 2 s
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (isnan(t) || isnan(h)) {
      Serial.println("DHT read failed - check wiring");
      return;
    }
    IoTZap.set("temp", t, 1);                // 1 decimal: 28.4
    IoTZap.set("hum", h, 0);                 // no decimals: 65
    IoTZap.publishData();                    // {"temp":28.4,"hum":65}
  }
}
