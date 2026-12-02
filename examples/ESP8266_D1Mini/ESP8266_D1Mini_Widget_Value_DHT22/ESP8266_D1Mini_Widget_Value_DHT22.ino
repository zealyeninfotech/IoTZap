/*
  IoT Zap - Widget: VALUE DISPLAY (temperature + humidity from a DHT22)     (Wemos / LOLIN D1 mini (ESP8266))

  Libraries (Library Manager): "DHT sensor library" by Adafruit  (+ "Adafruit Unified Sensor")
  Works the same with a DHT11: change DHTTYPE.

  Wiring on Wemos / LOLIN D1 mini (ESP8266) (to change a pin, edit its const line below):
      DHT_PIN  D4 (GPIO 2)        DHT22 DATA (VCC 3V3, GND; a 10k pull-up to VCC is recommended)
  Board note: Same D-pin names as NodeMCU. D3 (GPIO 0), D4 (GPIO 2) and D8 (GPIO 15) are boot pins.
              A0 reads 0..3.2 V.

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

const int DHT_PIN = D4;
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
