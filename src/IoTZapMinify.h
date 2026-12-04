/*
  IoTZapMinify - the SIMPLE way to talk to the IoT Zap app from an ESP32 / ESP8266 / ESP-01.

  Only the basics, in five lines:

      #include <IoTZapMinify.h>

      wifi("my-wifi", "my-password");                  // connect to WiFi
      iotzap.mqtt("broker.emqx.io", "1883");           // broker address and port
      iotzap.connect("iz/YOUR_USER_ID/YOUR_PROJECT_ID");   // copy from the app: Device setup info

      iotzap.loop();                                   // in loop(): keeps everything alive
      iotzap.onMessage();                              // the text the app just sent, e.g. {"led":1}
      iotzap.onMessageEquals("{\"led\":1}");           // true when the app sent exactly that
      iotzap.send("{\"led\":1}");                      // send text to the app
      iotzap.send("temp", 28.4);                       // shortcut for send("{\"temp\":28.4}")

  Not included (use IoTZap.h for these): TLS, AES encryption, other data formats, one handler per widget.
  Do not include IoTZap.h and IoTZapMinify.h in the same sketch.
  Needs the PubSubClient library (installed together with IoTZap by the Library Manager).
*/
#pragma once

#include <Arduino.h>
#include <PubSubClient.h>

#if defined(ESP32)
  #include <WiFi.h>
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
#else
  #error "IoTZapMinify supports ESP32 and ESP8266 boards only"
#endif

/** Connects to WiFi and waits (up to 30 seconds). Reconnects by itself later if the router is restarted. */
inline void wifi(const char *ssid, const char *password) {
#if defined(ESP8266)
  WiFi.persistent(false);                      // do not wear out the flash
#endif
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password);
  Serial.print("WiFi: connecting to ");
  Serial.print(ssid);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 30000) {
    delay(500);
    Serial.print(".");
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print(" connected, IP ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println(" FAILED. Check the name and password (2.4 GHz WiFi only). Still trying in the background.");
  }
}

class IoTZapMinify {
public:
  IoTZapMinify() : _mqtt(_net) {}

  /** Broker address and port, e.g. mqtt("broker.emqx.io", "1883"). Optional user name and password. */
  void mqtt(const char *host, const char *port = "1883", const char *user = nullptr, const char *password = nullptr) {
    _host = host;
    _port = (uint16_t)atoi(port);
    _user = user ? user : "";
    _pass = password ? password : "";
  }
  /** Same, with the port as a number: mqtt("broker.emqx.io", 1883). */
  void mqtt(const char *host, int port, const char *user = nullptr, const char *password = nullptr) {
    _host = host;
    _port = (uint16_t)port;
    _user = user ? user : "";
    _pass = password ? password : "";
  }

  /** Your project prefix from the app (dashboard menu > Device setup info), e.g. "iz/7462108984f6/660fe81fbe14".
      Connects to the broker. Call it once in setup(), after wifi() and mqtt(). */
  void connect(const char *prefix) {
    _prefix = prefix ? prefix : "";
    if (_prefix.length() && !_prefix.endsWith("/")) _prefix += "/";
    _dataTopic = _prefix + "home/data";        // device -> app
    _cmdTopic = _prefix + "home/cmd";          // app -> device
    if (_host.length() == 0) {
      Serial.println("IoTZap: call iotzap.mqtt(\"broker\", \"1883\") before iotzap.connect(...)");
      return;
    }
#if defined(ESP32)
    _clientId = "iz-" + String((uint32_t)ESP.getEfuseMac(), HEX);
#else
    _clientId = "iz-" + String(ESP.getChipId(), HEX);
#endif
    _mqtt.setServer(_host.c_str(), _port);
    _mqtt.setBufferSize(1024);
    _mqtt.setKeepAlive(30);
    _mqtt.setCallback([this](char *topic, uint8_t *payload, unsigned int length) { onPacket(topic, payload, length); });
    _ready = true;
    for (int i = 0; i < 5 && !_mqtt.connected(); i++) {
      if (tryConnect()) break;
      delay(2000);
    }
    _lastTry = millis();
  }

  /** Call it first thing in loop(). Keeps WiFi and MQTT alive and receives new messages. */
  void loop() {
    _msg = "";                                  // the previous message is gone
    if (!_ready) return;
    if (!_mqtt.connected()) {
      if (millis() - _lastTry >= 5000) {        // try again every 5 seconds
        _lastTry = millis();
        tryConnect();
      }
      return;
    }
    _mqtt.loop();
  }

  /** The newest message from the app (for example {"led":1}) until the next loop(), otherwise an empty text. */
  String onMessage() { return _msg; }

  /** true when the newest message equals this text. Spaces are ignored, so {"led": 1} equals {"led":1}. */
  bool onMessageEquals(const char *text) {
    if (_msg.length() == 0) return false;
    return squeeze(_msg) == squeeze(String(text));
  }

  /** Sends text to the app as it is, e.g. send("{\"led\":1}"). */
  bool send(const char *text) { return publishText(String(text)); }
  bool send(const String &text) { return publishText(text); }

  /** Sends one value: send("temp", 28.4) sends {"temp":28.4}. Use a pin key that exists in the app. */
  bool send(const char *key, double value) { return publishText("{\"" + String(key) + "\":" + number(value) + "}"); }
  /** Sends one text value: send("status", "online") sends {"status":"online"}. */
  bool send(const char *key, const char *value) { return publishText("{\"" + String(key) + "\":\"" + escape(value) + "\"}"); }
  bool send(const char *key, const String &value) { return send(key, value.c_str()); }

  /** true while connected to the broker. */
  bool connected() { return _mqtt.connected(); }

private:
  bool tryConnect() {
    if (WiFi.status() != WL_CONNECTED) return false;
    Serial.print("MQTT: connecting to ");
    Serial.print(_host);
    Serial.print(" ... ");
    bool ok = _user.length() ? _mqtt.connect(_clientId.c_str(), _user.c_str(), _pass.c_str())
                             : _mqtt.connect(_clientId.c_str());
    if (ok) {
      _mqtt.subscribe(_cmdTopic.c_str());
      Serial.println("connected");
    } else {
      Serial.print("failed (code ");
      Serial.print(_mqtt.state());
      Serial.println(")");
    }
    return ok;
  }

  void onPacket(char *topic, uint8_t *payload, unsigned int length) {
    if (_cmdTopic != topic) return;
    _msg = "";
    _msg.reserve(length);
    for (unsigned int i = 0; i < length; i++) _msg += (char)payload[i];
  }

  bool publishText(const String &text) {
    if (!_mqtt.connected()) return false;
    return _mqtt.publish(_dataTopic.c_str(), (const uint8_t *)text.c_str(), text.length(), false);
  }

  static String squeeze(const String &s) {
    String out;
    out.reserve(s.length());
    for (unsigned int i = 0; i < s.length(); i++) {
      char c = s[i];
      if (c != ' ' && c != '\t' && c != '\r' && c != '\n') out += c;
    }
    return out;
  }

  static String number(double v) {
    if (v == (double)(long)v && v > -1e9 && v < 1e9) return String((long)v);   // 1 instead of 1.00
    String s = String(v, 2);
    while (s.endsWith("0")) s.remove(s.length() - 1);                           // 28.40 -> 28.4
    if (s.endsWith(".")) s.remove(s.length() - 1);
    return s;
  }

  static String escape(const char *text) {
    String out;
    for (const char *p = text; *p; p++) {
      if (*p == '"' || *p == '\\') out += '\\';
      out += *p;
    }
    return out;
  }

  WiFiClient _net;                              // must be declared before _mqtt
  PubSubClient _mqtt;
  String _host, _user, _pass, _prefix, _dataTopic, _cmdTopic, _clientId, _msg;
  uint16_t _port = 1883;
  bool _ready = false;
  uint32_t _lastTry = 0;
};

static IoTZapMinify iotzap;
