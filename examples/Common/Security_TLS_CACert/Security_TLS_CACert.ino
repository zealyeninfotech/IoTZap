/*
  IoT Zap - SECURITY: MQTT over TLS WITH certificate check     (all ESP32 / ESP8266 boards)

  The board verifies the broker's certificate against a root CA you give it, so nobody can
  pretend to be your broker. It also needs the correct date/time, which the library fetches
  from NTP (pool.ntp.org) before connecting.

  How to get the root CA of YOUR broker (PEM text between BEGIN / END CERTIFICATE):
    - Cloud / public brokers: read the provider's docs for "CA certificate". Brokers that use a
      Let's Encrypt certificate (HiveMQ Cloud, or your own server) need "ISRG Root X1",
      downloadable at https://letsencrypt.org/certs/isrgrootx1.pem
    - Your own server:  openssl s_client -showcerts -connect your.broker.com:8883
      and copy the LAST certificate of the chain (the root), or your own CA file.
  Paste the text below, replacing the placeholder.

  In the app:  Transport: MQTT + TLS, port 8883. (The phone checks the certificate with its own trust store.)
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "your-broker.example.com";
const uint16_t PORT   = 8883;
const char* MQTT_USER = "";                  // many TLS brokers require a login: fill both in
const char* MQTT_PASS = "";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

// Paste the root CA here (keep the quotes and the \n line endings, or use a raw string as below).
const char* ROOT_CA = R"EOF(
-----BEGIN CERTIFICATE-----
PASTE THE ROOT CERTIFICATE OF YOUR BROKER HERE
-----END CERTIFICATE-----
)EOF";

uint32_t lastSend = 0;
int counter = 0;

void setup() {
  Serial.begin(115200);
  IoTZap.debug(true);
  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, PORT, MQTT_USER, MQTT_PASS);
  IoTZap.setProject(IZ_PREFIX);
  IoTZap.setCACert(ROOT_CA);                 // TLS + certificate verification
  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
  if (izEvery(lastSend, 5000)) IoTZap.send("counter", ++counter);
}
