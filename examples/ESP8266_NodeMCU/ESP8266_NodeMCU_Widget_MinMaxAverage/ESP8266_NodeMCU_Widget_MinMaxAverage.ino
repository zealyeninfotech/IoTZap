/*
  IoT Zap - Widget: MIN / MAX / AVERAGE     (ESP8266 NodeMCU / generic dev board)

  The widget does the maths itself from the readings the app receives - the device only has
  to send the value regularly. This example sends a simulated room temperature (a slow
  wave plus noise) so you can see the three numbers move without a sensor. To use a real
  one, replace readTemperature() (see Widget_Value_DHT22 or Widget_Thermometer).

  In the app:
    Pin:     temp / Number (unit C)
    Widget:  Min / Max / Average -> pin temp   (it calculates over the readings the app has stored)
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

uint32_t lastSend = 0;

float readTemperature() {
  return 24.0 + 4.0 * sin(millis() / 30000.0) + (random(-50, 50) / 100.0);
}

void setup() {
  Serial.begin(115200);
  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);
  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
  if (izEvery(lastSend, 2000)) IoTZap.send("temp", readTemperature(), 1);
}
