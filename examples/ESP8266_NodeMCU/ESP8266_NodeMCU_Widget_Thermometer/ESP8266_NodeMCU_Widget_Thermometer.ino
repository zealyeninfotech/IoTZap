/*
  IoT Zap - Widget: THERMOMETER (DS18B20 waterproof probe)     (ESP8266 NodeMCU / generic dev board)

  Libraries (Library Manager): "OneWire" by Paul Stoffregen, "DallasTemperature" by Miles Burton

  Wiring on ESP8266 NodeMCU / generic dev board (to change a pin, edit its const line below):
      ONE_WIRE_PIN  D4 (GPIO 2)        DS18B20 DATA (red 3V3, black GND, a 4.7k pull-up DATA -> 3V3 is required)
  Board note: D3 (GPIO 0), D4 (GPIO 2) and D8 (GPIO 15) are boot pins: do not hold them at the wrong level at power-up.
              A0 reads 0..3.2 V on NodeMCU boards (0..1 V on a bare ESP8266 chip).

  In the app:
    Pin:     water / Number (unit C)
    Widget:  Thermometer -> pin water, Min 0, Max 100, unit C
             Tip: High alarm 80 colours the thermometer red when the water is too hot.
*/
#include <IoTZap.h>
#include <OneWire.h>
#include <DallasTemperature.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int ONE_WIRE_PIN = D4;

OneWire oneWire(ONE_WIRE_PIN);
DallasTemperature probe(&oneWire);
uint32_t lastSend = 0;

void setup() {
  Serial.begin(115200);
  probe.begin();

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);
  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
  if (izEvery(lastSend, 5000)) {
    probe.requestTemperatures();
    float c = probe.getTempCByIndex(0);
    if (c == DEVICE_DISCONNECTED_C || c == 85.0) {         // -127 = not found, 85 = sensor not ready
      Serial.println("DS18B20 not found / not ready");
      return;
    }
    IoTZap.send("water", c, 1);
  }
}
