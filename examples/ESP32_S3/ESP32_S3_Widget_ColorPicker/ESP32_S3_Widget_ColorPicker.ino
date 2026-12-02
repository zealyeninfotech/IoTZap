/*
  IoT Zap - Widget: COLOUR PICKER     (ESP32-S3 (DevKitC-1))

  The colour widget sends a hex colour such as "#FF3B30". The sketch turns it into red,
  green and blue PWM values for a common-cathode RGB LED (or an RGB strip through 3 MOSFETs).

  Wiring on ESP32-S3 (DevKitC-1) (to change a pin, edit its const line below):
      PIN_R  GPIO 4             red   (common-cathode RGB LED + 220 ohm, or a MOSFET gate)
      PIN_G  GPIO 5             green
      PIN_B  GPIO 6             blue
  Board note: The on-board LED is an RGB LED driven through LED_BUILTIN (GPIO 48 on DevKitC-1 v1.0, GPIO 38 on v1.1).
              GPIO 19/20 are USB, 26-37 may be used by flash / PSRAM. For Serial over the USB port choose
              Tools > USB CDC On Boot > Enabled.

  For a WS2812 / NeoPixel strip keep the parsing part (parseHex) and call your
  Adafruit_NeoPixel / FastLED fill function with r, g, b instead of setRgb().

  In the app:
    Pin:     color / Text
    Widget:  Colour picker -> pin color
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int PIN_R = 4, PIN_G = 5, PIN_B = 6;

String currentColor = "#000000";

void setRgb(uint8_t r, uint8_t g, uint8_t b) {
  analogWrite(PIN_R, r);
  analogWrite(PIN_G, g);
  analogWrite(PIN_B, b);
}

// "#RRGGBB" -> r, g, b. Returns false if the text is not a colour.
bool parseHex(String hex, uint8_t& r, uint8_t& g, uint8_t& b) {
  hex.trim();
  if (hex.startsWith("#")) hex.remove(0, 1);
  if (hex.length() != 6) return false;
  char* end = nullptr;
  long rgb = strtol(hex.c_str(), &end, 16);
  if (*end != '\0') return false;
  r = (rgb >> 16) & 0xFF;
  g = (rgb >> 8) & 0xFF;
  b = rgb & 0xFF;
  return true;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_R, OUTPUT);
  pinMode(PIN_G, OUTPUT);
  pinMode(PIN_B, OUTPUT);
  setRgb(0, 0, 0);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);

  IoTZap.on("color", [](const String& v) {
    uint8_t r, g, b;
    if (!parseHex(v, r, g, b)) return;
    setRgb(r, g, b);
    currentColor = v;
    IoTZap.send("color", currentColor);                // the widget highlights the active colour
  });
  IoTZap.onConnect([]() { IoTZap.send("color", currentColor); });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
}
