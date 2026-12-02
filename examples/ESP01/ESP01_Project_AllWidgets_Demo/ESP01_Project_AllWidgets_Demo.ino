/*
  IoT Zap - PROJECT: ALL 25 WIDGETS DEMO     (ESP-01 / ESP-01S (ESP8266), no extra hardware)

  One sketch that feeds and listens to EVERY widget type, using simulated sensors. Flash it,
  create the pins and widgets below in the app, and you get a complete live dashboard.

  App project: Parsing JSON, Command format JSON, QoS 0.   (Pin key / type  ->  widget)

  CONTROLS (the app sends, the board echoes the real state back)
    sw        Boolean   Switch                 on 1 / off 0
    btn       Boolean   Push button            on 1 / off 0   (momentary)
    slider    Number    Slider                 0..100
    knob      Number    Knob                   0..100
    step      Number    Stepper                10..30, step 0.5
    sel       Text      Selector               options:  Off=off / Eco=eco / Turbo=turbo
    color     Text      Colour picker
    dpad      Text      Direction pad          options:  up,down,left,right,stop
    note      Text      Text box

  DISPLAYS (the board sends)
    temp      Number    Value display, Thermometer (0..50), Gauge (0..50), Value + trend,
                        Min/Max/Average, Line chart, Multi-line chart (extra keys hum,dew),
                        Area chart, Pie chart "readings" mode ...   - one pin, several widgets
    hum       Number    Value display, Area chart, Donut gauge (0..100)
    dew       Number    (third line of the multi-line chart)
    speed     Number    Speedometer (0..60 km/h)
    level     Number    Tank level (0..100), Progress bar (0..100)
    battery   Number    Battery (0..100)
    door      Boolean   LED
    events    Number    Bar chart
    p1,p2,p3  Number    Pie chart (main pin p1, extra keys p2,p3)

  Tip: add alarms (e.g. temp High 35, battery Low 20) to see widgets change colour.

  Wiring on ESP-01 / ESP-01S (ESP8266) (to change a pin, edit its const line below):
      LED_PIN  GPIO 2             on-board LED (driven by the 'sw' switch)
  Board note: ESP-01 only exposes GPIO 0 and GPIO 2 (and TX/RX). GPIO 0 must be HIGH and GPIO 2 HIGH at boot:
              keep relays / sensors from pulling them LOW while the board starts. No analog input on this module,
              so examples that need an ADC or more than two pins are not generated for it.
*/
#include <IoTZap.h>

const char* WIFI_SSID = "your-wifi-name";
const char* WIFI_PASS = "your-wifi-password";
const char* BROKER    = "broker.emqx.io";
const char* IZ_PREFIX = "iz/7462108984f6/660fe81fbe14/";

const int LED_PIN = 2;  const int LED_ON = LOW;

// ---- state of the controls (what the board "has done") ----
int   swState = 0, btnState = 0;
float sliderVal = 50, knobVal = 30, stepVal = 21.5;
String selVal = "off", colorVal = "#34C759", dpadVal = "stop", noteVal = "hello";

uint32_t lastFast = 0, lastSlow = 0, lastEvents = 0;
int battery = 100;
int events = 0;

void sendControlState() {
  IoTZap.set("sw", swState);
  IoTZap.set("btn", btnState);
  IoTZap.set("slider", sliderVal, 0);
  IoTZap.set("knob", knobVal, 0);
  IoTZap.set("step", stepVal, 1);
  IoTZap.set("sel", selVal);
  IoTZap.set("color", colorVal);
  IoTZap.set("dpad", dpadVal);
  IoTZap.set("note", noteVal);
  IoTZap.publishData();
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, !LED_ON);

  IoTZap.setWiFi(WIFI_SSID, WIFI_PASS);
  IoTZap.setBroker(BROKER, 1883);
  IoTZap.setProject(IZ_PREFIX);

  // ---- 9 control widgets ----
  IoTZap.on("sw", [](const String& v) {
    swState = v.toInt() ? 1 : 0;
    digitalWrite(LED_PIN, swState ? LED_ON : !LED_ON);          // the switch drives the on-board LED
    IoTZap.send("sw", swState);
  });
  IoTZap.on("btn", [](const String& v) {
    btnState = v.toInt() ? 1 : 0;
    IoTZap.send("btn", btnState);
  });
  IoTZap.on("slider", [](const String& v) { sliderVal = v.toFloat(); IoTZap.send("slider", sliderVal, 0); });
  IoTZap.on("knob",   [](const String& v) { knobVal = v.toFloat();   IoTZap.send("knob", knobVal, 0); });
  IoTZap.on("step",   [](const String& v) { stepVal = v.toFloat();   IoTZap.send("step", stepVal, 1); });
  IoTZap.on("sel",    [](const String& v) { selVal = v;              IoTZap.send("sel", selVal); });
  IoTZap.on("color",  [](const String& v) { colorVal = v;            IoTZap.send("color", colorVal); });
  IoTZap.on("dpad",   [](const String& v) { dpadVal = v;             IoTZap.send("dpad", dpadVal); });
  IoTZap.on("note",   [](const String& v) { noteVal = v;             IoTZap.send("note", noteVal); });

  IoTZap.onConnect([]() { sendControlState(); });
  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
  float t = millis() / 1000.0;

  // ---- fast simulated sensors, every 2 s ----
  if (izEvery(lastFast, 2000)) {
    float temp = 25 + 8 * sin(t / 40.0) + random(-20, 20) / 100.0;       // ~17..33 C
    float hum  = 55 + 20 * sin(t / 55.0 + 1.5);
    float dew  = temp - (100 - hum) / 5.0;                               // simple approximation
    float speed = 30 + 28 * sin(t / 14.0);                               // 2..58 km/h
    float level = 50 + 45 * sin(t / 90.0 + 3);                           // tank fills and empties

    IoTZap.set("temp", temp, 1);
    IoTZap.set("hum", hum, 0);
    IoTZap.set("dew", dew, 1);
    IoTZap.set("speed", speed, 0);
    IoTZap.set("level", level, 0);
    IoTZap.set("door", (int)(sin(t / 25.0) > 0.7));                      // LED: sometimes "open"
    IoTZap.publishData();
  }

  // ---- slow values, every 10 s ----
  if (izEvery(lastSlow, 10000)) {
    battery = (battery <= 5) ? 100 : battery - 2;                        // drains, then "recharges"
    IoTZap.set("battery", battery);
    IoTZap.set("p1", random(10, 40));                                    // pie slices
    IoTZap.set("p2", random(10, 40));
    IoTZap.set("p3", random(10, 40));
    IoTZap.publishData();
  }

  // ---- bar chart: event count per 15 s ----
  if (izEvery(lastEvents, 15000)) {
    events = random(0, 20);
    IoTZap.send("events", events);
  }
}
