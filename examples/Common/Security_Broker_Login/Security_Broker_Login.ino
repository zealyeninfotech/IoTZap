/*
  IoT Zap - SECURITY: broker username + password     (all ESP32 / ESP8266 boards)

  Most private brokers (Mosquitto with a password file, EMQX, HiveMQ Cloud, a VPS) require a login.
  Use the same user name and password as in the app's project settings (Broker > Authentication).
  Always combine a login with TLS (Security_TLS_Insecure / Security_TLS_CACert) when the
  broker is on the internet - otherwise the password travels in clear text.

  In the app:  Project > Broker > Username / Password   (same values as below)
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "your-broker.example.com";
const uint16_t PORT   = 1883;
const char* MQTT_USER = "esp-device";
const char* MQTT_PASS = "a-long-random-password";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

uint32_t lastSend = 0;
int counter = 0;

void setup() {
  Serial.begin(115200);
  IoTZap.debug(true);                        // "MQTT connect failed, state 5" = not authorised: wrong user / password
  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, PORT, MQTT_USER, MQTT_PASS);
  IoTZap.setProject(IZ_PREFIX);
  IoTZap.setClientId("esp-livingroom");      // optional: a fixed id (one per device!) instead of the chip id
  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
  if (izEvery(lastSend, 5000)) IoTZap.send("counter", ++counter);
}
