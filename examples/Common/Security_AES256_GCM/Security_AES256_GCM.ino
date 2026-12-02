/*
  IoT Zap - SECURITY: AES-256-GCM message encryption     (all ESP32 / ESP8266 boards)

  Every message is encrypted, so even the broker (or anyone on a public broker) sees only
  gibberish like  "q3Jk9...==". The format is the IoT Zap standard:
      key     = SHA-256(passphrase + salt words)
      message = Base64( IV[12] + ciphertext + tag[16] )   (a fresh random IV every message)
  Messages that fail the GCM check (wrong key, tampered) are silently dropped.

  Works for both directions: sensor data you send AND widget commands you receive.

  In the app:
    Project > Security: Encrypt messages ON, Method AES-GCM, Key size 256,
                        Key from: SHA-256 of passphrase + salt, Passphrase = same as below,
                        Salt words = same as SALT below (leave empty here and in the app if you use none).
    Pins:    temp / Number            relay1 / Boolean
    Widgets: Value display -> temp,   Switch -> relay1
  A passphrase needs 6+ characters; use a long one. Raise the buffer for long messages if needed.
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const char* PASSPHRASE = "change-this-long-secret";
const char* SALT       = "";                 // optional "salt words", same as in the app

// The output is the on-board LED, so no wiring is needed (IZ_LED_PIN / IZ_LED_ON come from IoTZap.h).
// For a relay or fan use your own pin instead and see the Widget examples of your board.

uint32_t lastSend = 0;

void setup() {
  Serial.begin(115200);
  IoTZap.debug(true);
  pinMode(IZ_LED_PIN, OUTPUT);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);
  IoTZap.setEncryption(PASSPHRASE, SALT);    // everything sent and received is now AES-256-GCM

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
