# IoTZap

Arduino library for **ESP8266** and **ESP32** boards that talk to the **IoT Zap** app (Blynk-style MQTT dashboard for Android).
It handles WiFi, MQTT (plain or TLS), the app's private topics, widget commands and optional AES-256-GCM encryption, so a sketch can be this short:

```cpp
#include <IoTZap.h>

void setup() {
  IoTZap.setWiFi("my-wifi", "my-password");
  IoTZap.setBroker("broker.emqx.io", 1883);
  IoTZap.setProject("iz/7462108984f6/660fe81fbe14/");      // copy from the app: Device setup info

  IoTZap.on("relay1", [](const String& v) {                 // a Switch widget with pin key "relay1"
    digitalWrite(LED_BUILTIN, v.toInt() ? LOW : HIGH);
    IoTZap.send("relay1", v.toInt());                       // report the real state back
  });
  IoTZap.begin();
}

void loop() {
  IoTZap.loop();
  static uint32_t last = 0;
  if (izEvery(last, 5000)) IoTZap.send("temp", 28.4);       // a Value / Gauge / Chart widget on pin "temp"
}
```

## The simple version: IoTZapMinify (new in 1.0.1)

New to Arduino? Use `IoTZapMinify.h`. It only does the basics: connect, **send** and **receive**. No callbacks, no JSON code.

```cpp
#include <IoTZapMinify.h>

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);

  wifi("YOUR_WIFI_SSID", "YOUR_WIFI_PASSWORD");
  iotzap.mqtt("broker.emqx.io", "1883");
  iotzap.connect("iz/YOUR_USER_ID/YOUR_PROJECT_ID");      // copy from the app: Device setup info
}

void loop() {
  iotzap.loop();                                          // keeps MQTT alive and checks for new messages

  String message = iotzap.onMessage();                    // what the app just sent, e.g. {"led":1}
  if (message != "") Serial.println(message);

  if (iotzap.onMessageEquals("{\"led\":1}")) {            // exact match (spaces are ignored)
    digitalWrite(LED_BUILTIN, HIGH);
    iotzap.send("{\"led\":1}");                           // tell the app the new state
  }
}
```

| Call | What it does |
|---|---|
| `wifi(ssid, password)` | Connects to WiFi (waits up to 30 s, reconnects by itself later) |
| `iotzap.mqtt(host, "1883")` | Broker address and port (optional 3rd and 4th argument: user name and password) |
| `iotzap.connect(prefix)` | Connects to the broker. The prefix is the one from the app's *Device setup info* |
| `iotzap.loop()` | First line of `loop()`. Keeps everything alive and receives messages |
| `iotzap.onMessage()` | The message the app sent in this pass (a `String`), otherwise `""` |
| `iotzap.onMessageEquals("{\"led\":1}")` | `true` when the message is exactly that text |
| `iotzap.send("{\"led\":1}")` | Sends the text to the app as it is |
| `iotzap.send("temp", 28.4)` | Shortcut for `send("{\"temp\":28.4}")` (also works with text: `send("status", "online")`) |

Examples: *File > Examples > IoTZap > &lt;your board&gt; > &lt;Board&gt;_Minify_Basic* (LED switch) and *&lt;Board&gt;_Minify_Send_Receive* (LED switch plus a number sent every 5 seconds).
The simple version has no TLS, no encryption, no slider / colour values and no per-widget handlers. When you need those, switch to the full `IoTZap.h` below.
Use one of the two headers in a sketch, not both.

## Supported boards

| Chip | Boards |
|---|---|
| ESP8266 | ESP-01 / ESP-01S, NodeMCU / generic dev boards, Wemos / LOLIN D1 mini |
| ESP32 | ESP32 DevKit, Wemos D1 mini ESP32 |
| ESP32-S3 | S3 DevKitC-1 |
| ESP32-C3 | C3 DevKitM-1 |

Needs the **esp32 (Espressif) core 3.x** and/or the **esp8266 core 3.x**, plus the libraries **PubSubClient** and **ArduinoJson 7** (installed automatically by the Library Manager).

## Examples

*File > Examples > IoTZap* has one folder per board (`ESP32`, `ESP32_C3`, `ESP01`, `ESP8266_D1Mini`, ...). Each holds the same set of sketches, with the
pins of that board in `const int ... = ...;` lines at the top:

- `<Board>_Minify_Basic` and `<Board>_Minify_Send_Receive` - the **simple version** (`IoTZapMinify.h`, see below), best for beginners
- `<Board>_Basic_LED` - control the on-board LED from the app
- `<Board>_Widget_*` - one sketch per widget: Switch, PushButton, Slider, Knob, Stepper, Selector, ColorPicker, DirectionPad, TextBox, Value_DHT22, LED, Gauge, Speedometer, DonutGauge, ProgressBar, Tank, Thermometer, Battery, ValueTrend, MinMaxAverage
- `<Board>_Chart_*` - Line, Line_XvsY, Area, Bar, MultiLine, Pie, Pie_Readings
- `<Board>_Project_*` - AllWidgets_Demo (no hardware needed), SmartHome, WeatherStation, RC_Car, RGB_Lamp, Greenhouse

The **Common** folder has the examples that need no wiring and are the same for every board: first steps, data formats (JSON, nested JSON, key=value, list,
plain text per topic, start/end markers), command formats, automations, alarms, TLS, broker login, AES-256-GCM and deep sleep.

An example is only provided for a board that has the pins it needs (the ESP-01 has two GPIOs and no ADC, so it has no Gauge or RC car).
Every sketch lists the pins and widgets to create in the app in its first comment.

## API

```cpp
IoTZap.setWiFi(ssid, pass);
IoTZap.setBroker(host, port, user, pass);                 // user / pass optional
IoTZap.setProject(prefix, "home/data", "home/cmd");       // or setTopics(fullDataTopic, fullCmdTopic)
IoTZap.setSecure(true);                                   // TLS, no certificate check (port 8883)
IoTZap.setCACert(rootCaPem);                              // TLS with certificate check
IoTZap.setEncryption("passphrase", "salt");               // AES-256-GCM = the app's default
IoTZap.setMarkers('#', '$');                              // start / end markers
IoTZap.setDataFormat(IZ_DATA_KEYVALUE);                   // device -> app: IZ_DATA_JSON (default) | IZ_DATA_KEYVALUE
IoTZap.setCommandFormat(IZ_CMD_VALUE_ONLY);               // app -> device: IZ_CMD_JSON (default) | IZ_CMD_KEYVALUE | IZ_CMD_VALUE_ONLY
IoTZap.setRetain(true);  IoTZap.debug(true);

IoTZap.on("key", [](const String& value) { ... });        // command for one pin key
IoTZap.onAny([](const String& key, const String& value) { ... });
IoTZap.onConnect([]() { ... });
IoTZap.subscribe("alerts", [](const String& topic, const String& body) { ... });

IoTZap.begin();   IoTZap.loop();
IoTZap.send("temp", 28.4);                                // one value
IoTZap.set("temp", 28.4, 1).set("hum", 65);  IoTZap.publishData();   // several values, one message
IoTZap.data["room"]["temp"] = 21;                         // nested JSON (ArduinoJson document)
IoTZap.sendText("28.4,65,1");   IoTZap.sendRaw("temp", "28.4");
```

`IZ_LED_PIN` / `IZ_LED_ON` give the on-board LED of the selected board.

## Limits

- Devices use MQTT over TCP or TLS. WebSocket transports are for the phone only.
- Encryption: AES-256-GCM (SHA-256 key, optional salt words). Other AES modes are not implemented on the device.
- PubSubClient publishes with QoS 0 and a 1024 byte buffer (`IoTZap.setBufferSize()` before `begin()`).
- ESP8266 + TLS + AES needs a lot of RAM; keep those sketches small. ESP-01 modules cannot run the analog examples (no ADC pin).

## Changelog

- **1.0.1** - New `IoTZapMinify.h`, a very simple way to send and receive (5 lines, no callbacks), and the `Minify_Basic` and `Minify_Send_Receive` examples for every board.
- **1.0.0** - First release: `IoTZap.h` with WiFi, MQTT, TLS, AES-256-GCM, all data and command formats, and examples for every widget on ESP32, ESP32 Mini, ESP32-S3, ESP32-C3, ESP8266 NodeMCU, ESP8266 D1 Mini and ESP-01.

## License

MIT. See `LICENSE`.
