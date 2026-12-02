/*
  IoT Zap - SECURITY: everything together     (all ESP32 / ESP8266 boards)

  The most secure setup the app supports, all layers at once:
    1. Private topic prefix   iz/<hash of your e-mail>/<project id>/...   (strangers can't guess it)
    2. TLS                    traffic is encrypted on the wire, broker certificate is verified
    3. Broker login           user name + password
    4. AES-256-GCM            messages stay unreadable even for the broker itself

  Fill in your broker details, paste its root CA, and match the app's project settings.

  In the app:
    Transport: MQTT + TLS, port 8883       Broker > Username / Password: as below
    Security:  Encrypt ON, AES-GCM, 256, SHA-256 key, passphrase + salt as below
    Pins:      temp / Number, relay1 / Boolean
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "your-broker.example.com";
const uint16_t PORT   = 8883;
const char* MQTT_USER = "esp-device";
const char* MQTT_PASS = "a-long-random-password";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";
const char* PASSPHRASE = "change-this-long-secret";
const char* SALT       = "pepper salt words";

const char* ROOT_CA = R"EOF(
-----BEGIN CERTIFICATE-----
PASTE THE ROOT CERTIFICATE OF YOUR BROKER HERE
-----END CERTIFICATE-----
)EOF";

// The output is the on-board LED, so no wiring is needed (IZ_LED_PIN / IZ_LED_ON come from IoTZap.h).
// For a relay or fan use your own pin instead and see the Widget examples of your board.

uint32_t lastSend = 0;

void setup() {
  Serial.begin(115200);
  IoTZap.debug(true);
  pinMode(IZ_LED_PIN, OUTPUT);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, PORT, MQTT_USER, MQTT_PASS);
  IoTZap.setProject(IZ_PREFIX);
  IoTZap.setCACert(ROOT_CA);
  IoTZap.setEncryption(PASSPHRASE, SALT);

  IoTZap.on("relay1", [](const String& v) {
    digitalWrite(IZ_LED_PIN, v.toInt() ? IZ_LED_ON : !IZ_LED_ON);
    IoTZap.send("relay1", v.toInt() ? 1 : 0);
  });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
  if (izEvery(lastSend, 5000)) IoTZap.send("temp", 24.0 + random(0, 50) / 10.0, 1);
}
