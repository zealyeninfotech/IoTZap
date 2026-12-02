#include "IoTZap.h"
#include <math.h>
#include <time.h>

#if defined(ESP32)
  #include <mbedtls/gcm.h>
  #include <mbedtls/sha256.h>
  #include <esp_random.h>
#else
  #include <bearssl/bearssl.h>
#endif

IoTZapClient IoTZap;

IoTZapClient::IoTZapClient() { memset(_key, 0, sizeof(_key)); }

// ====================================================================== configuration

void IoTZapClient::setWiFi(const char *ssid, const char *password) { _ssid = ssid; _wifiPass = password; }

void IoTZapClient::setBroker(const char *host, uint16_t port, const char *user, const char *password) {
  _host = host;
  _port = port;
  _user = user ? user : "";
  _pass = password ? password : "";
}

void IoTZapClient::setClientId(const char *id) { _clientId = id; }

void IoTZapClient::setProject(const char *prefix, const char *dataTopic, const char *cmdTopic) {
  _prefix = prefix ? prefix : "";
  if (_prefix.length() && !_prefix.endsWith("/")) _prefix += "/";
  String d = dataTopic, c = cmdTopic;
  while (d.startsWith("/")) d.remove(0, 1);
  while (c.startsWith("/")) c.remove(0, 1);
  _dataTopic = _prefix + d;
  _cmdTopic = _prefix + c;
}

void IoTZapClient::setTopics(const char *fullDataTopic, const char *fullCmdTopic, const char *prefix) {
  _dataTopic = fullDataTopic;
  _cmdTopic = fullCmdTopic;
  _prefix = prefix ? prefix : "";
  if (_prefix.length() && !_prefix.endsWith("/")) _prefix += "/";
}

void IoTZapClient::setSecure(bool insecure) { _tls = true; _insecure = insecure; _ca = ""; }

void IoTZapClient::setCACert(const char *pem) { _tls = true; _insecure = false; _ca = pem; }

void IoTZapClient::setEncryption(const char *passphrase, const char *salt) {
  String s = String(passphrase) + String(salt ? salt : "");
  sha256((const uint8_t *)s.c_str(), s.length(), _key);
  _encrypt = true;
}

void IoTZapClient::setMarkers(char startChar, char endChar) { _start = startChar; _end = endChar; }

// ====================================================================== run

void IoTZapClient::log(const String &s) {
  if (_debug) Serial.println("[IoTZap] " + s);
}

void IoTZapClient::startWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.begin(_ssid.c_str(), _wifiPass.c_str());
}

void IoTZapClient::setupClient() {
  if (_tls) {
    WiFiClientSecure *c = new WiFiClientSecure();
    if (_insecure || _ca.length() == 0) {
      c->setInsecure();
    } else {
      // Certificate checks need the real date and time.
      configTime(0, 0, "pool.ntp.org", "time.nist.gov");
      uint32_t t0 = millis();
      while (time(nullptr) < 1700000000 && millis() - t0 < 15000) delay(200);
#if defined(ESP32)
      c->setCACert(_ca.c_str());
#else
      _x509 = new BearSSL::X509List(_ca.c_str());
      c->setTrustAnchors(_x509);
#endif
    }
    _net = c;
  } else {
    _net = new WiFiClient();
  }
  _mqtt.setClient(*_net);
  _mqtt.setServer(_host.c_str(), _port);
  _mqtt.setBufferSize(_bufSize);
  _mqtt.setKeepAlive(30);
  _mqtt.setSocketTimeout(8);
  _mqtt.setCallback([this](char *t, uint8_t *p, unsigned int n) { onMessage(t, p, n); });
}

void IoTZapClient::begin() {
  if (_clientId.length() == 0) {
#if defined(ESP32)
    _clientId = "iz-" + String((uint32_t)ESP.getEfuseMac(), HEX);
#else
    _clientId = "iz-" + String(ESP.getChipId(), HEX);
#endif
  }
  startWiFi();
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) {
    delay(300);
    if (_debug) Serial.print(".");
  }
  if (WiFi.status() == WL_CONNECTED) log("WiFi connected, IP " + WiFi.localIP().toString());
  else log("WiFi not connected yet, will keep trying");
  setupClient();
  _started = true;
}

void IoTZapClient::connectMqtt() {
  log("connecting to " + _host + ":" + String(_port));
  bool ok = _user.length() ? _mqtt.connect(_clientId.c_str(), _user.c_str(), _pass.c_str())
                           : _mqtt.connect(_clientId.c_str());
  if (!ok) {
    log("MQTT connect failed, state " + String(_mqtt.state()));
    return;
  }
  log("MQTT connected");
  // value-only commands arrive on <cmd topic>/<key>; the wildcard also covers <cmd topic> itself.
  if (_cmdFmt == IZ_CMD_VALUE_ONLY) _mqtt.subscribe((_cmdTopic + "/#").c_str());
  else _mqtt.subscribe(_cmdTopic.c_str());
  for (auto &s : _subs) _mqtt.subscribe((_prefix + s.name).c_str());
  if (_onConnect) _onConnect();
}

void IoTZapClient::loop() {
  if (!_started) return;
  if (WiFi.status() != WL_CONNECTED) return;      // auto-reconnect is on
  if (!_mqtt.connected()) {
    if ((int32_t)(millis() - _nextTry) >= 0) {
      connectMqtt();
      _nextTry = millis() + 5000;
    }
    return;
  }
  _mqtt.loop();
}

int IoTZapClient::wifiQuality() const {
  if (WiFi.status() != WL_CONNECTED) return 0;
  int rssi = WiFi.RSSI();
  if (rssi <= -100) return 0;
  if (rssi >= -50) return 100;
  return 2 * (rssi + 100);
}

// ====================================================================== receive

void IoTZapClient::on(const char *key, ValueHandler h) { _handlers.push_back({String(key), h}); }

void IoTZapClient::subscribe(const char *subTopic, TopicHandler h) {
  String n = subTopic;
  while (n.startsWith("/")) n.remove(0, 1);
  _subs.push_back({n, h});
  if (_mqtt.connected()) _mqtt.subscribe((_prefix + n).c_str());
}

String IoTZapClient::variantToString(JsonVariantConst v) {
  if (v.is<const char *>()) return String(v.as<const char *>());
  String s;
  serializeJson(v, s);
  return s;
}

void IoTZapClient::dispatch(const String &key, const String &value) {
  log("command " + key + " = " + value);
  for (auto &h : _handlers)
    if (h.key == key && h.fn) h.fn(value);
  if (_any) _any(key, value);
}

void IoTZapClient::parseCommand(const String &body) {
  if (_cmdFmt == IZ_CMD_KEYVALUE) {
    int start = 0;
    while (start <= (int)body.length()) {
      int end = body.indexOf(_sep, start);
      if (end < 0) end = body.length();
      String part = body.substring(start, end);
      int eq = part.indexOf('=');
      if (eq < 0) eq = part.indexOf(':');
      if (eq > 0) {
        String k = part.substring(0, eq), v = part.substring(eq + 1);
        k.trim();
        v.trim();
        dispatch(k, v);
      }
      start = end + 1;
    }
  } else {
    JsonDocument doc;
    if (deserializeJson(doc, body)) { log("command is not valid JSON"); return; }
    if (doc.is<JsonObject>()) {
      for (JsonPair kv : doc.as<JsonObject>()) dispatch(String(kv.key().c_str()), variantToString(kv.value()));
    }
  }
}

void IoTZapClient::onMessage(char *topic, uint8_t *payload, unsigned int len) {
  String body;
  body.reserve(len + 1);
  for (unsigned int i = 0; i < len; i++) body += (char)payload[i];
  body.trim();
  if (_encrypt) {
    String plain;
    if (!decrypt(body, plain)) { log("could not decrypt message (wrong passphrase / salt?)"); return; }
    body = plain;
    body.trim();
  }
  if (_start) {
    if (body.length() == 0 || body[0] != _start) { log("missing start marker"); return; }
    body.remove(0, 1);
  }
  if (_end) {
    if (body.length() == 0 || body[body.length() - 1] != _end) { log("missing end marker"); return; }
    body.remove(body.length() - 1);
  }
  body.trim();

  String t = topic;
  for (auto &s : _subs) {
    if (t == _prefix + s.name) { if (s.fn) s.fn(s.name, body); return; }
  }
  if (t == _cmdTopic) {
    if (_cmdFmt == IZ_CMD_VALUE_ONLY) return;      // value-only messages always have a key in the topic
    parseCommand(body);
  } else if (t.startsWith(_cmdTopic + "/")) {
    dispatch(t.substring(_cmdTopic.length() + 1), body);
  }
}

// ====================================================================== send

double IoTZapClient::roundTo(double v, uint8_t decimals) {
  if (isnan(v) || isinf(v)) return v;
  double m = 1;
  for (uint8_t i = 0; i < decimals; i++) m *= 10;
  return round(v * m) / m;
}

bool IoTZapClient::publishTo(const String &fullTopic, const String &body, bool retain) {
  if (!_mqtt.connected()) { log("not connected, message dropped"); return false; }
  String p = body;
  if (_start) p = String(_start) + p;
  if (_end) p += String(_end);
  if (_encrypt) p = encrypt(p);
  bool ok = _mqtt.publish(fullTopic.c_str(), (const uint8_t *)p.c_str(), p.length(), retain);
  log(String(ok ? "sent " : "FAILED ") + fullTopic + " : " + body);
  return ok;
}

bool IoTZapClient::sendText(const String &body) { return publishTo(_dataTopic, body, _retain); }

bool IoTZapClient::sendRaw(const char *subTopic, const String &value) {
  String n = subTopic;
  while (n.startsWith("/")) n.remove(0, 1);
  return publishTo(_dataTopic + "/" + n, value, _retain);   // the app listens on <data topic>/# in this mode
}

bool IoTZapClient::publishData() {
  JsonObject obj = data.as<JsonObject>();
  if (data.isNull() || obj.size() == 0) return false;
  String body;
  if (_dataFmt == IZ_DATA_KEYVALUE) {
    bool first = true;
    for (JsonPair kv : obj) {
      if (!first) body += _sep;
      first = false;
      body += kv.key().c_str();
      body += "=";
      body += variantToString(kv.value());
    }
  } else {
    serializeJson(data, body);
  }
  data.clear();
  return sendText(body);
}

// ====================================================================== crypto (AES-256-GCM, Base64(IV12 + ciphertext + tag16))

void IoTZapClient::sha256(const uint8_t *in, size_t n, uint8_t *out32) {
#if defined(ESP32)
  mbedtls_sha256(in, n, out32, 0);                 // 0 = SHA-256 (not SHA-224)
#else
  br_sha256_context c;
  br_sha256_init(&c);
  br_sha256_update(&c, in, n);
  br_sha256_out(&c, out32);
#endif
}

void IoTZapClient::randomBytes(uint8_t *buf, size_t n) {
#if defined(ESP32)
  esp_fill_random(buf, n);
#else
  for (size_t i = 0; i < n; i += 4) {
    uint32_t r = RANDOM_REG32;
    memcpy(buf + i, &r, (n - i) < 4 ? (n - i) : 4);
  }
#endif
}

bool IoTZapClient::gcm(bool enc, const uint8_t *iv, const uint8_t *in, size_t n, uint8_t *out, uint8_t *tag) {
#if defined(ESP32)
  mbedtls_gcm_context g;
  mbedtls_gcm_init(&g);
  mbedtls_gcm_setkey(&g, MBEDTLS_CIPHER_ID_AES, _key, 256);
  int rc;
  if (enc) rc = mbedtls_gcm_crypt_and_tag(&g, MBEDTLS_GCM_ENCRYPT, n, iv, 12, nullptr, 0, in, out, 16, tag);
  else rc = mbedtls_gcm_auth_decrypt(&g, n, iv, 12, nullptr, 0, tag, 16, in, out);
  mbedtls_gcm_free(&g);
  return rc == 0;
#else
  br_aes_ct_ctr_keys bc;
  br_gcm_context gc;
  br_aes_ct_ctr_init(&bc, _key, 32);
  br_gcm_init(&gc, &bc.vtable, br_ghash_ctmul32);
  br_gcm_reset(&gc, iv, 12);
  br_gcm_flip(&gc);                                 // no additional authenticated data
  if (out != in && n) memcpy(out, in, n);
  br_gcm_run(&gc, enc ? 1 : 0, out, n);
  if (enc) { br_gcm_get_tag(&gc, tag); return true; }
  return br_gcm_check_tag(&gc, tag) == 1;
#endif
}

String IoTZapClient::encrypt(const String &plain) {
  size_t n = plain.length();
  std::vector<uint8_t> buf(12 + n + 16);
  randomBytes(buf.data(), 12);
  gcm(true, buf.data(), (const uint8_t *)plain.c_str(), n, buf.data() + 12, buf.data() + 12 + n);
  return b64encode(buf.data(), buf.size());
}

bool IoTZapClient::decrypt(const String &b64, String &plain) {
  std::vector<uint8_t> raw;
  if (!b64decode(b64, raw) || raw.size() < 12 + 16) return false;
  size_t n = raw.size() - 12 - 16;
  std::vector<uint8_t> out(n + 1);
  if (!gcm(false, raw.data(), raw.data() + 12, n, out.data(), raw.data() + 12 + n)) return false;
  out[n] = 0;
  plain = String((const char *)out.data());
  return true;
}

static const char B64_CHARS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

String IoTZapClient::b64encode(const uint8_t *d, size_t n) {
  String out;
  out.reserve((n + 2) / 3 * 4 + 1);
  for (size_t i = 0; i < n; i += 3) {
    uint32_t b0 = d[i], b1 = (i + 1 < n) ? d[i + 1] : 0, b2 = (i + 2 < n) ? d[i + 2] : 0;
    out += B64_CHARS[b0 >> 2];
    out += B64_CHARS[((b0 & 3) << 4) | (b1 >> 4)];
    out += (i + 1 < n) ? B64_CHARS[((b1 & 15) << 2) | (b2 >> 6)] : '=';
    out += (i + 2 < n) ? B64_CHARS[b2 & 63] : '=';
  }
  return out;
}

bool IoTZapClient::b64decode(const String &s, std::vector<uint8_t> &out) {
  out.clear();
  uint32_t acc = 0;
  int bits = 0;
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '=' || c == '\r' || c == '\n' || c == ' ') continue;
    if (c == '-') c = '+';
    if (c == '_') c = '/';
    const char *p = strchr(B64_CHARS, c);
    if (!p || c == 0) return false;
    acc = (acc << 6) | (uint32_t)(p - B64_CHARS);
    bits += 6;
    if (bits >= 8) {
      bits -= 8;
      out.push_back((acc >> bits) & 0xFF);
    }
  }
  return true;
}
