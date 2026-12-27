/*
  Pet Feeder - May cho meo an tu dong (ESP32 DevKit V1, PlatformIO + MQTT)
  Cho an theo THOI GIAN MO CUA (khong loadcell), dong bo Node-RED Dashboard.
  Linh kien: servo SG90, buzzer, LED, LCD I2C 16x2, nut bam, HC-SR04 (phat hien vat gan), DHT11 (nhiet do + do am)

  HC-SR04: VCC 5V, GND, TRIG -> GPIO5, ECHO -> cau phan ap -> GPIO19
           (ECHO ra 5V: noi tiep dien tro 1k roi 2k xuong GND, lay diem giua vao GPIO19)

  DHT11 (module 3 chan): VCC -> 3V3, GND -> GND, DATA -> GPIO27
        (neu dung con 4 chan roi: them dien tro 10k keo len giua DATA va VCC)

  MQTT (petfeeder/<DEVICE_ID>/...):
    Nhan:  cmd/feed     (bat ky noi dung)
           cmd/config   {"interval_min":60,"open_ms":1500,"auto":true,"detect_cm":30}  (khoa nao cung tuy chon)
    Gui:   status       {"state","auto","next_feed_s","cat","dist_cm","detect_cm","temp","hum","count","interval_min","open_ms"} moi 1 giay
           event/feed   {"source","duration_ms","count"}
           event/cat    {"detected":true|false}
           online       "online" / "offline" (retained, Last Will)

  Chi can 2 file: platformio.ini va src/main.cpp.
*/

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>
#include <DHT.h>

// ---------- CHAN KET NOI ----------
#define SERVO_PIN    18
#define LCD_SDA      21
#define LCD_SCL      22
#define LED_PIN      25
#define BUZZER_PIN   26
#define TRIG_PIN     5
#define ECHO_PIN     19   // qua cau phan ap 1k (noi tiep) + 2k (xuong GND)
#define DHT_PIN      27
#define BUTTON_PIN   14   // nut noi GPIO14 -> GND
#define DHT_TYPE     DHT11

// ---------- WIFI ----------
// !!! Truoc khi dua len GitHub public: doi 2 dong nay thanh "TEN_WIFI" / "MAT_KHAU_WIFI"
const char* WIFI_SSID = "MiMover_5070bf_MI";
const char* WIFI_PASS = "tam05112005";

// ---------- MQTT ----------
const char*    MQTT_SERVER = "broker.hivemq.com";
const uint16_t MQTT_PORT   = 1883;
const char*    DEVICE_ID   = "tam01";   // phai GIONG topic tren Node-RED

// ---------- THAM SO MAC DINH (doi duoc tu Dashboard) ----------
unsigned long feedDurationMs = 1500UL;    // thoi gian mo cua hat (ms)
unsigned long feedIntervalMs = 60000UL;   // chu ky cho an (1 phut, chi de thu)
bool autoFeedEnabled         = true;
int  detectCm                = 30;        // vat gan hon so nay (cm) -> "phat hien meo"

const int SERVO_CLOSE_ANGLE = 0;
const int SERVO_OPEN_ANGLE  = 90;
const uint8_t LCD_ADDR      = 0x27;       // thu 0x3F neu LCD khong len
const unsigned long DHT_READ_MS  = 2000UL; // DHT11 doc toi da 1 lan/giay, dung 2 giay cho chac
const unsigned long MEASURE_MS   = 100UL;  // do khoang cach moi 100 ms
const unsigned long NEAR_HOLD_MS = 3000UL; // giu bao "phat hien" 3 giay sau lan cuoi

LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);
Servo feeder;
DHT dht(DHT_PIN, DHT_TYPE);
WiFiClient espClient;
PubSubClient mqtt(espClient);

String topicCmdFeed, topicCmdConfig, topicStatus, topicOnline, topicEventFeed, topicEventCat;

unsigned long lastFeedTime   = 0;
unsigned long lastStatusTime = 0;
unsigned long lastMqttRetry  = 0;
unsigned long lastDhtRead    = 0;
unsigned long lastCatEventTime = 0;
unsigned long lastMeasure    = 0;
unsigned long lastNearTime   = 0;
unsigned long feedCount      = 0;

float temperatureC = NAN;     // NAN = chua doc duoc / loi
float humidityPct  = NAN;

float lastDistance = -1;      // cm, -1 = khong co tin hieu doi
int   nearCount    = 0;

bool lastButtonState = HIGH;
bool lastNearState   = false;
bool isFeeding       = false;
bool feedRequested   = false;   // lenh cho an tu MQTT, thuc hien trong loop()
String lastMsg       = "";

// ---------- LCD (ghi de, khong clear -> khong nhap nhay) ----------
String pad16(const String &s) {
  String r = s.substring(0, 16);
  while (r.length() < 16) r += ' ';
  return r;
}

void showMessage(const String &line1, const String &line2 = "") {
  String key = line1 + "|" + line2;
  if (key == lastMsg) return;
  lastMsg = key;
  lcd.setCursor(0, 0);
  lcd.print(pad16(line1));
  lcd.setCursor(0, 1);
  lcd.print(pad16(line2));
}

// ---------- DHT11 ----------
void updateDht() {
  if (millis() - lastDhtRead < DHT_READ_MS) return;
  lastDhtRead = millis();

  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (isnan(t) || isnan(h)) {
    temperatureC = NAN;
    humidityPct  = NAN;
    Serial.println("[DHT] Doc loi, kiem tra day DATA / nguon");
  } else {
    temperatureC = t;
    humidityPct  = h;
  }
}

// ---------- HC-SR04 ----------
float readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long dur = pulseIn(ECHO_PIN, HIGH, 25000UL);   // toi da ~4 m
  if (dur == 0) return -1;
  return dur * 0.0343f / 2.0f;
}

// Can 2 lan do lien tiep < nguong moi tinh la co vat (chong nhieu)
void updateDistance() {
  if (millis() - lastMeasure < MEASURE_MS) return;
  lastMeasure = millis();
  lastDistance = readDistanceCm();
  bool close = (lastDistance > 0 && lastDistance < detectCm);
  nearCount = close ? nearCount + 1 : 0;
  if (nearCount >= 2) lastNearTime = millis();
}

bool objectNear() {
  return lastNearTime != 0 && millis() - lastNearTime < NEAR_HOLD_MS;
}

unsigned long remainingSec() {
  unsigned long el = millis() - lastFeedTime;
  return el >= feedIntervalMs ? 0 : (feedIntervalMs - el) / 1000;
}

// ---------- MQTT publish ----------
void publishStatus(const char* state = "idle") {
  if (!mqtt.connected()) return;

  JsonDocument doc;
  doc["state"]        = state;
  doc["auto"]         = autoFeedEnabled;
  doc["next_feed_s"]  = autoFeedEnabled ? (long)remainingSec() : -1L;
  if (!isnan(temperatureC) && !isnan(humidityPct)) {
    doc["temp"] = temperatureC;
    doc["hum"]  = humidityPct;
  }
  doc["cat"]          = objectNear();
  doc["dist_cm"]      = lastDistance < 0 ? -1 : (int)(lastDistance + 0.5f);
  doc["detect_cm"]    = detectCm;
  doc["count"]        = feedCount;
  doc["interval_min"] = feedIntervalMs / 60000UL;
  doc["open_ms"]      = feedDurationMs;

  char buf[320];
  size_t n = serializeJson(doc, buf, sizeof(buf));
  if (n > 0) mqtt.publish(topicStatus.c_str(), buf, false);
}

void publishFeedEvent(const char* source) {
  if (!mqtt.connected()) return;

  JsonDocument ev;
  ev["source"]      = source;
  ev["duration_ms"] = feedDurationMs;
  ev["count"]       = feedCount;

  char buf[160];
  size_t n = serializeJson(ev, buf, sizeof(buf));
  if (n > 0) mqtt.publish(topicEventFeed.c_str(), buf, false);
}

// ---------- CHO AN ----------
void feed(const char* source) {
  isFeeding = true;
  digitalWrite(BUZZER_PIN, HIGH);   // buzzer active; neu la passive thi dung tone()
  digitalWrite(LED_PIN, HIGH);
  showMessage("feeding", source);
  publishStatus("feeding");

  feeder.write(SERVO_OPEN_ANGLE);   // mo cua hat
  unsigned long t0 = millis();
  while (millis() - t0 < feedDurationMs) {   // giu mo, van duy tri MQTT
    if (mqtt.connected()) mqtt.loop();
    delay(10);
  }
  feeder.write(SERVO_CLOSE_ANGLE);  // dong cua hat
  delay(300);

  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_PIN, LOW);

  feedCount++;
  lastFeedTime = millis();
  lastMsg = "";
  isFeeding = false;
  feedRequested = false;            // bo lenh trung xuat hien trong luc dang cho an

  publishFeedEvent(source);
  Serial.printf("[FEED] source=%s count=%lu duration=%lu ms\n", source, feedCount, feedDurationMs);
  publishStatus("idle");
}

// ---------- NHAN LENH MQTT ----------
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String t(topic);
  Serial.printf("[MQTT IN] %s (%u byte)\n", t.c_str(), length);

  if (t == topicCmdFeed) {
    if (!isFeeding) feedRequested = true;     // cho an trong loop(), khong chan o day
    return;
  }

  if (t == topicCmdConfig) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, payload, length);
    if (err) {
      Serial.printf("[MQTT] JSON loi: %s\n", err.c_str());
      return;
    }

    bool restartTimer = false;

    if (doc["auto"].is<bool>()) {
      bool a = doc["auto"].as<bool>();
      if (a && !autoFeedEnabled) restartTimer = true;   // bat lai -> dem lai tu dau
      autoFeedEnabled = a;
    }
    if (doc["interval_min"].is<int>()) {
      int mins = doc["interval_min"].as<int>();
      if (mins >= 1 && mins <= 1440 && (unsigned long)mins * 60000UL != feedIntervalMs) {
        feedIntervalMs = (unsigned long)mins * 60000UL;
        restartTimer = true;
      }
    }
    if (doc["open_ms"].is<int>()) {
      int ms = doc["open_ms"].as<int>();
      if (ms >= 100 && ms <= 10000) feedDurationMs = ms;
    }

    if (doc["detect_cm"].is<int>()) {
      int cm = doc["detect_cm"].as<int>();
      if (cm >= 5 && cm <= 200) detectCm = cm;
    }

    if (restartTimer) lastFeedTime = millis();
    lastMsg = "";
    publishStatus("config_updated");
  }
}

// ---------- KET NOI ----------
// Khong chan chuong trinh: thu lai Wi-Fi moi 10 giay. wait=true chi dung trong setup().
void ensureWiFi(bool wait = false) {
  static unsigned long lastTry = 0;
  if (WiFi.status() == WL_CONNECTED) return;
  if (lastTry != 0 && millis() - lastTry < 10000) return;
  lastTry = millis();

  WiFi.mode(WIFI_STA);
  WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE, IPAddress(8, 8, 8, 8), IPAddress(1, 1, 1, 1));
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  if (wait) {
    showMessage("Dang noi WiFi...", WIFI_SSID);
    unsigned long s = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - s < 15000) delay(250);
    if (WiFi.status() == WL_CONNECTED)
      Serial.printf("[WIFI] OK IP=%s\n", WiFi.localIP().toString().c_str());
    else
      Serial.println("[WIFI] Timeout, chay offline");
  }
}

void ensureMQTT() {
  if (WiFi.status() != WL_CONNECTED || mqtt.connected()) return;

  String clientId = String("esp32-petfeeder-") + DEVICE_ID + "-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  Serial.printf("[MQTT] Dang ket noi %s ...\n", clientId.c_str());

  // Last Will: mat ket noi dot ngot thi broker tu bao "offline"
  bool ok = mqtt.connect(clientId.c_str(), nullptr, nullptr,
                         topicOnline.c_str(), 1, true, "offline");
  if (ok) {
    Serial.println("[MQTT] Da ket noi");
    mqtt.publish(topicOnline.c_str(), "online", true);
    mqtt.subscribe(topicCmdFeed.c_str(), 1);
    mqtt.subscribe(topicCmdConfig.c_str(), 1);
    publishStatus("idle");
  } else {
    Serial.printf("[MQTT] That bai rc=%d\n", mqtt.state());
  }
}

// ---------- SETUP / LOOP ----------
void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(TRIG_PIN, LOW);

  String prefix  = String("petfeeder/") + DEVICE_ID + "/";
  topicCmdFeed   = prefix + "cmd/feed";
  topicCmdConfig = prefix + "cmd/config";
  topicStatus    = prefix + "status";
  topicOnline    = prefix + "online";
  topicEventFeed = prefix + "event/feed";
  topicEventCat  = prefix + "event/cat";

  Wire.begin(LCD_SDA, LCD_SCL);
  lcd.init();
  lcd.backlight();
  lcd.clear();
  showMessage("Khoi dong...");

  feeder.setPeriodHertz(50);
  feeder.attach(SERVO_PIN, 500, 2400);
  feeder.write(SERVO_CLOSE_ANGLE);

  dht.begin();

  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setBufferSize(512);
  mqtt.setKeepAlive(30);
  mqtt.setSocketTimeout(3);
  mqtt.setCallback(mqttCallback);

  ensureWiFi(true);
  ensureMQTT();

  showMessage("San sang", DEVICE_ID);
  delay(800);

  lastFeedTime   = millis();
  lastStatusTime = millis();
  lastDhtRead    = millis() - DHT_READ_MS;   // doc DHT ngay vong dau
}

void loop() {
  // Ket noi
  ensureWiFi();
  if (WiFi.status() == WL_CONNECTED) {
    if (!mqtt.connected()) {
      if (millis() - lastMqttRetry >= 3000) {
        lastMqttRetry = millis();
        ensureMQTT();
      }
    } else {
      mqtt.loop();
    }
  }

  // 1) Nut bam vat ly
  bool btn = digitalRead(BUTTON_PIN);
  if (lastButtonState == HIGH && btn == LOW) {
    delay(30);   // chong doi
    if (digitalRead(BUTTON_PIN) == LOW) feed("button");
  }
  lastButtonState = btn;

  // 2) Lenh cho an tu Dashboard
  if (feedRequested) {
    feedRequested = false;
    feed("dashboard");
  }

  // 3) Cho an tu dong theo chu ky
  if (autoFeedEnabled && millis() - lastFeedTime >= feedIntervalMs) {
    feed("auto");
  }

  // 4) HC-SR04: do khoang cach, gui su kien khi doi trang thai
  updateDistance();
  bool near = objectNear();
  if (near != lastNearState) {
    if (mqtt.connected()) {
      if (near) {
        if (millis() - lastCatEventTime >= 5000) {
          mqtt.publish(topicEventCat.c_str(), "{\"detected\":true}", false);
          lastCatEventTime = millis();
        }
      } else {
        mqtt.publish(topicEventCat.c_str(), "{\"detected\":false}", false);
      }
    }
    publishStatus("idle");
    lastNearState = near;
  }

  // Doc nhiet do, do am
  updateDht();

  // 5) Bao trang thai dinh ky (1 giay)
  if (millis() - lastStatusTime >= 1000) {
    lastStatusTime = millis();
    publishStatus("idle");
  }

  // 6) LCD: dong 1 = dem nguoc cho an (hoac "phat hien meo"), dong 2 = nhiet do / do am
  String l1;
  if (near) {
    l1 = "phat hien meo";
  } else {
    l1 = String("An tiep:") + (autoFeedEnabled ? String(remainingSec()) + "s" : String("TAT"));
    l1 += mqtt.connected() ? " [M]" : " [-]";
  }

  String l2;
  if (isnan(temperatureC) || isnan(humidityPct)) {
    l2 = "DHT11 loi";
  } else {
    l2 = "T:" + String((int)(temperatureC + 0.5f)) + "C  H:" + String((int)(humidityPct + 0.5f)) + "%";
  }
  showMessage(l1, l2);

  delay(20);
}