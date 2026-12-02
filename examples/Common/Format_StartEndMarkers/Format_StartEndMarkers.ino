/*
  IoT Zap - START / END MARKERS     (all ESP32 / ESP8266 boards)

  Markers frame every message, e.g. #...$ . The app ignores anything that does not start and end
  with them (garbage, half messages, other devices on the same topic). It works with every
  parsing mode, in both directions - the library adds them when sending and strips them when
  receiving commands.

      sent by the device:   #{"temp":24.5,"hum":51}$
      sent by the app:      #{"relay1":1}$

  In the app:
    Project > Parsing > Start marker: #     End marker: $
    Pins:    temp / Number, hum / Number, relay1 / Boolean
    Widgets: Value display on temp and hum, Switch on relay1
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

// The output is the on-board LED, so no wiring is needed (IZ_LED_PIN / IZ_LED_ON come from IoTZap.h).
// For a relay or fan use your own pin instead and see the Widget examples of your board.

uint32_t lastSend = 0;

void setup() {
  Serial.begin(115200);
  pinMode(IZ_LED_PIN, OUTPUT);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);
  IoTZap.setMarkers('#', '$');               // must match the project's start / end markers

  IoTZap.on("relay1", [](const String& v) {
    digitalWrite(IZ_LED_PIN, v.toInt() ? IZ_LED_ON : !IZ_LED_ON);
    IoTZap.send("relay1", v.toInt() ? 1 : 0);
  });

  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
  if (izEvery(lastSend, 4000)) {
    IoTZap.set("temp", 24.0 + random(0, 50) / 10.0, 1);
    IoTZap.set("hum", 50 + random(0, 20));
    IoTZap.publishData();                    // #{"temp":26.3,"hum":58}$
  }
}
