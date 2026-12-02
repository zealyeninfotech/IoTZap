/*
  IoT Zap - SECURITY: MQTT over TLS (encrypted, certificate NOT checked)     (all ESP32 / ESP8266 boards)

  Project > Transport: MQTT + TLS, port 8883.
  Traffic cannot be read by someone sniffing the WiFi, but the board does not verify WHO the
  broker is - so this is for testing. For real use, see Security_TLS_CACert.

  ESP8266 note: TLS needs plenty of RAM; it works on ESP8266 but keep sketches small.

  In the app:  Transport: MQTT + TLS, port 8883, same broker host as below.
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const uint16_t PORT   = 8883;                // TLS port of the broker
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

uint32_t lastSend = 0;
int counter = 0;

void setup() {
  Serial.begin(115200);
  IoTZap.debug(true);
  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, PORT);
  IoTZap.setProject(IZ_PREFIX);
  IoTZap.setSecure(true);                    // TLS, no certificate check
  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
  if (izEvery(lastSend, 5000)) IoTZap.send("counter", ++counter);
}
