/*
  IoTZap - ESP32 / ESP8266 helper for the IoT Zap app (MQTT dashboard).

  What it does for you
    * connects WiFi and the MQTT broker (plain TCP or TLS) and reconnects by itself
    * builds the topics the app uses:   <prefix><data topic>   (device -> app)
                                        <prefix><command topic> (app -> device)
    * sends data as JSON, key=value text, or any text you build (lists, plain values)
    * parses the commands the widgets send (JSON {"relay1":1}, key=value, or value-only)
      and calls your handler:  IoTZap.on("relay1", [](const String& v){ ... });
    * optional start/end markers (#...$) and AES-256-GCM encryption that matches the app

  Needs the libraries PubSubClient (Nick O'Leary) and ArduinoJson 7 (Benoit Blanchon).
  Boards: ESP32 Arduino core 3.x, ESP8266 Arduino core 3.x.
*/
#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <functional>
#include <vector>

#if defined(ESP32)
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#else
  #error "IoTZap supports ESP32 and ESP8266 boards only"
#endif
#include <WiFiClientSecure.h>

// Interrupt handlers: the attribute has a different name on old ESP8266 cores.
#ifndef IRAM_ATTR
  #define IRAM_ATTR ICACHE_RAM_ATTR
#endif

// On-board LED of the selected board, for the board-neutral examples: IZ_LED_PIN and the level that lights it.
// Define IZ_LED_PIN / IZ_LED_ON yourself (before including IoTZap.h) for a board that is not listed.
#ifndef IZ_LED_PIN
  #if defined(ESP8266)
    #define IZ_LED_PIN LED_BUILTIN              // ESP8266 / ESP-01 / D1 mini: active LOW
    #define IZ_LED_ON  LOW
  #elif defined(ARDUINO_NOLOGO_ESP32C3_SUPER_MINI)
    #define IZ_LED_PIN LED_BUILTIN              // ESP32-C3 SuperMini: GPIO 8, active LOW
    #define IZ_LED_ON  LOW
  #elif defined(LED_BUILTIN)
    #define IZ_LED_PIN LED_BUILTIN              // ESP32 family (RGB LED boards are driven by the core)
    #define IZ_LED_ON  HIGH
  #else
    #define IZ_LED_PIN 2
    #define IZ_LED_ON  HIGH
  #endif
#endif

/** How the DEVICE sends sensor data (must match the project's "Parsing" setting in the app). */
enum IZDataFormat { IZ_DATA_JSON, IZ_DATA_KEYVALUE };

/** How the APP sends widget commands (must match the project's "Command format" setting). */
enum IZCommandFormat { IZ_CMD_JSON, IZ_CMD_KEYVALUE, IZ_CMD_VALUE_ONLY };

/** Handy non-blocking timer:  if (izEvery(last, 5000)) { ... }   (declare: static uint32_t last = 0;) */
inline bool izEvery(uint32_t &last, uint32_t intervalMs) {
  uint32_t now = millis();
  if (now - last >= intervalMs) { last = now; return true; }
  return false;
}

class IoTZapClient {
public:
  typedef std::function<void(const String &value)> ValueHandler;
  typedef std::function<void(const String &key, const String &value)> KeyHandler;
  typedef std::function<void(const String &subTopic, const String &body)> TopicHandler;

  IoTZapClient();

  // ------------------------------------------------------------ configuration (call before begin())
  void setWiFi(const char *ssid, const char *password);
  void setBroker(const char *host, uint16_t port = 1883, const char *user = nullptr, const char *password = nullptr);
  void setClientId(const char *id);

  /** prefix = everything in front of the topic names, e.g. "iz/7462108984f6/660fe81fbe14/" ("" when the app's
      "unique topic" option is off). Copy it from the app: dashboard menu > Device setup info. */
  void setProject(const char *prefix, const char *dataTopic = "home/data", const char *cmdTopic = "home/cmd");
  /** Alternative: give the two complete topics exactly as the app shows them. */
  void setTopics(const char *fullDataTopic, const char *fullCmdTopic, const char *prefix = "");

  /** TLS. insecure=true encrypts but does NOT check the broker's certificate (testing). */
  void setSecure(bool insecure = true);
  /** TLS with certificate check: pass the broker's root CA in PEM format. */
  void setCACert(const char *pem);

  /** AES-256-GCM, same as the app's default (key = SHA-256(passphrase + salt)). */
  void setEncryption(const char *passphrase, const char *salt = "");
  /** Start / end markers around every message, e.g. '#' and '$'. Use 0 for none. */
  void setMarkers(char startChar, char endChar);
  void setDataFormat(IZDataFormat f) { _dataFmt = f; }
  void setCommandFormat(IZCommandFormat f) { _cmdFmt = f; }
  /** Separator for key=value lists (default ','). */
  void setSeparator(char sep) { _sep = sep; }
  /** Send data with the MQTT retain flag (the broker keeps the last value for new subscribers). */
  void setRetain(bool r) { _retain = r; }
  void setBufferSize(uint16_t bytes) { _bufSize = bytes; }
  void debug(bool on = true) { _debug = on; }

  // ------------------------------------------------------------ run
  /** Connects WiFi (waits up to ~20 s) and prepares MQTT. Put it at the end of setup(). */
  void begin();
  /** Call it on every pass of loop(): keeps WiFi/MQTT alive and delivers commands. */
  void loop();
  bool connected() { return _mqtt.connected(); }

  // ------------------------------------------------------------ receive (app -> device)
  /** Handler for one pin key: on("relay1", [](const String& v){ digitalWrite(5, v.toInt()); }); */
  void on(const char *key, ValueHandler h);
  /** Handler for every command that arrives (any key). */
  void onAny(KeyHandler h) { _any = h; }
  /** Runs every time the MQTT connection is (re)established - good place to publish the initial state. */
  void onConnect(std::function<void()> h) { _onConnect = h; }
  /** Extra topic below the prefix (e.g. a custom automation message topic). Handler gets the decrypted body. */
  void subscribe(const char *subTopic, TopicHandler h);

  // ------------------------------------------------------------ send (device -> app)
  /** Collect several values, then publishData(). Nested JSON works too: IoTZap.data["room"]["temp"] = 21; */
  JsonDocument data;

  template <typename T> IoTZapClient &set(const char *key, T value) { data[key] = value; return *this; }
  IoTZapClient &set(const char *key, float value, uint8_t decimals = 2) { data[key] = roundTo(value, decimals); return *this; }
  IoTZapClient &set(const char *key, double value, uint8_t decimals = 2) { data[key] = roundTo(value, decimals); return *this; }

  /** Sends everything collected with set() / data[...] as ONE message, then clears it. */
  bool publishData();
  /** set() + publishData() in one call. */
  template <typename T> bool send(const char *key, T value) { set(key, value); return publishData(); }
  bool send(const char *key, float value, uint8_t decimals = 2) { set(key, value, decimals); return publishData(); }
  bool send(const char *key, double value, uint8_t decimals = 2) { set(key, value, decimals); return publishData(); }

  /** Sends any text you built (e.g. a delimited list "28.4,65,1") to the data topic. Markers/encryption apply. */
  bool sendText(const String &body);
  /** "Plain text per topic" mode: sends one value to <data topic>/<subTopic>, e.g. sendRaw("temp", "28.4")
      goes to iz/.../home/data/temp. The pin's "Sub-topic" in the app is "temp". */
  bool sendRaw(const char *subTopic, const String &value);
  /** Low level: send a body to a full topic. */
  bool publishTo(const String &fullTopic, const String &body, bool retain = false);

  // ------------------------------------------------------------ info
  const String &dataTopic() const { return _dataTopic; }
  const String &cmdTopic() const { return _cmdTopic; }
  const String &prefix() const { return _prefix; }
  /** WiFi signal as 0..100 %. */
  int wifiQuality() const;

private:
  struct Handler { String key; ValueHandler fn; };
  struct Sub { String name; TopicHandler fn; };

  static double roundTo(double v, uint8_t decimals);
  void log(const String &s);
  void startWiFi();
  void setupClient();
  void connectMqtt();
  void onMessage(char *topic, uint8_t *payload, unsigned int len);
  void dispatch(const String &key, const String &value);
  void parseCommand(const String &body);
  static String variantToString(JsonVariantConst v);

  // crypto
  String encrypt(const String &plain);
  bool decrypt(const String &b64, String &plain);
  bool gcm(bool encrypt, const uint8_t *iv, const uint8_t *in, size_t n, uint8_t *out, uint8_t *tag);
  static void sha256(const uint8_t *in, size_t n, uint8_t *out32);
  static void randomBytes(uint8_t *buf, size_t n);
  static String b64encode(const uint8_t *d, size_t n);
  static bool b64decode(const String &s, std::vector<uint8_t> &out);

  String _ssid, _wifiPass, _host, _user, _pass, _clientId;
  uint16_t _port = 1883;
  String _prefix, _dataTopic, _cmdTopic;
  bool _tls = false, _insecure = true;
  String _ca;
  Client *_net = nullptr;
#if defined(ESP8266)
  BearSSL::X509List *_x509 = nullptr;
#endif
  PubSubClient _mqtt;

  bool _encrypt = false;
  uint8_t _key[32];
  char _start = 0, _end = 0, _sep = ',';
  IZDataFormat _dataFmt = IZ_DATA_JSON;
  IZCommandFormat _cmdFmt = IZ_CMD_JSON;
  bool _retain = false, _debug = false, _started = false;
  uint16_t _bufSize = 1024;
  uint32_t _nextTry = 0;

  std::vector<Handler> _handlers;
  std::vector<Sub> _subs;
  KeyHandler _any;
  std::function<void()> _onConnect;
};

extern IoTZapClient IoTZap;
