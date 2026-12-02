/*
  IoT Zap - PROJECT: RGB MOOD LAMP     (ESP32-S3 (DevKitC-1))

  Power switch, colour picker, brightness slider and an effect selector
  (static / breathe / rainbow / blink) for an RGB LED or a strip driven by 3 MOSFETs.

  Wiring on ESP32-S3 (DevKitC-1) (to change a pin, edit its const line below):
      PIN_R  GPIO 4             red   (common-cathode RGB LED + 220 ohm, or MOSFET gates)
      PIN_G  GPIO 5             green
      PIN_B  GPIO 6             blue
  Board note: The on-board LED is an RGB LED driven through LED_BUILTIN (GPIO 48 on DevKitC-1 v1.0, GPIO 38 on v1.1).
              GPIO 19/20 are USB, 26-37 may be used by flash / PSRAM. For Serial over the USB port choose
              Tools > USB CDC On Boot > Enabled.

  In the app: Parsing JSON.
    Pins:    power / Boolean     color / Text     bright / Number     effect / Text
    Widgets: Switch -> power
             Colour picker -> color
             Slider -> bright (0..100 %)
             Selector -> effect, options:  Static=static / Breathe=breathe / Rainbow=rainbow / Blink=blink
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int PIN_R = 4, PIN_G = 5, PIN_B = 6;

int powerOn = 1;
int brightness = 80;                         // percent
String effect = "static";
String colorHex = "#007AFF";
uint8_t baseR = 0, baseG = 122, baseB = 255;
uint32_t lastFrame = 0;

void output(float r, float g, float b, float scale) {
  scale = powerOn ? scale * brightness / 100.0 : 0;
  analogWrite(PIN_R, (int)constrain(r * scale, 0, 255));
  analogWrite(PIN_G, (int)constrain(g * scale, 0, 255));
  analogWrite(PIN_B, (int)constrain(b * scale, 0, 255));
}

// hue 0..360 -> r, g, b (full saturation / value)
void hueToRgb(float h, float& r, float& g, float& b) {
  float x = 1 - fabs(fmod(h / 60.0, 2) - 1);
  if (h < 60) { r = 1; g = x; b = 0; }
  else if (h < 120) { r = x; g = 1; b = 0; }
  else if (h < 180) { r = 0; g = 1; b = x; }
  else if (h < 240) { r = 0; g = x; b = 1; }
  else if (h < 300) { r = x; g = 0; b = 1; }
  else { r = 1; g = 0; b = x; }
  r *= 255; g *= 255; b *= 255;
}

bool parseHex(String hex, uint8_t& r, uint8_t& g, uint8_t& b) {
  hex.trim();
  if (hex.startsWith("#")) hex.remove(0, 1);
  if (hex.length() != 6) return false;
  char* end = nullptr;
  long rgb = strtol(hex.c_str(), &end, 16);
  if (*end != '\0') return false;
  r = (rgb >> 16) & 0xFF; g = (rgb >> 8) & 0xFF; b = rgb & 0xFF;
  return true;
}

void sendState() {
  IoTZap.set("power", powerOn);
  IoTZap.set("color", colorHex);
  IoTZap.set("bright", brightness);
  IoTZap.set("effect", effect);
  IoTZap.publishData();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_R, OUTPUT); pinMode(PIN_G, OUTPUT); pinMode(PIN_B, OUTPUT);
  output(baseR, baseG, baseB, 1);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);

  IoTZap.on("power", [](const String& v) { powerOn = v.toInt() ? 1 : 0; IoTZap.send("power", powerOn); });
  IoTZap.on("bright", [](const String& v) { brightness = constrain(v.toInt(), 0, 100); IoTZap.send("bright", brightness); });
  IoTZap.on("effect", [](const String& v) { effect = v; IoTZap.send("effect", effect); });
  IoTZap.on("color", [](const String& v) {
    if (parseHex(v, baseR, baseG, baseB)) { colorHex = v; effect = "static"; sendState(); }
  });
  IoTZap.onConnect([]() { sendState(); });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();

  if (izEvery(lastFrame, 20)) {              // 50 frames per second
    float t = millis() / 1000.0;
    if (effect == "rainbow") {
      float r, g, b;
      hueToRgb(fmod(t * 40.0, 360.0), r, g, b);
      output(r, g, b, 1);
    } else if (effect == "breathe") {
      output(baseR, baseG, baseB, 0.15 + 0.85 * (0.5 + 0.5 * sin(t * 2.0)));
    } else if (effect == "blink") {
      output(baseR, baseG, baseB, ((int)(t * 2) % 2) ? 1.0 : 0.0);
    } else {
      output(baseR, baseG, baseB, 1);        // static
    }
  }
}
