/*
  May cho meo an tu dong - ESP32 DevKit V1 (PlatformIO)
  Phien ban KHONG loadcell: servo mo trong mot khoang thoi gian co dinh.
  Linh kien: servo SG90, buzzer, LED, LCD I2C 16x2, nut bam, PIR HC-SR501
*/

#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>

// ---------- CHAN KET NOI (theo so do) ----------
#define SERVO_PIN    18
#define LCD_SDA      21
#define LCD_SCL      22
#define LED_PIN      25
#define BUZZER_PIN   26
#define PIR_PIN      27
#define BUTTON_PIN   14   // nut noi GPIO14 -> GND

// ---------- THAM SO ----------
const unsigned long FEED_DURATION_MS = 1500UL;  // !!! thoi gian mo cua hat, DO THUC TE de ra ~50g roi chinh
const unsigned long FEED_INTERVAL_MS = 60000UL; // 1 phut / lan
const int SERVO_CLOSE_ANGLE = 0;
const int SERVO_OPEN_ANGLE  = 90;
const uint8_t LCD_ADDR = 0x27;                  // neu LCD khong len thi thu 0x3F

LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);
Servo feeder;

unsigned long lastFeedTime = 0;
bool lastButtonState = HIGH;
String lastMsg = "";

// In 2 dong len LCD (chi cap nhat khi noi dung thay doi)
void showMessage(const String &line1, const String &line2 = "") {
  String key = line1 + "|" + line2;
  if (key == lastMsg) return;
  lastMsg = key;
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

// Cho an: mo servo 0->90, giu FEED_DURATION_MS, roi dong lai
void feed() {
  digitalWrite(BUZZER_PIN, HIGH);   // neu buzzer passive: dung tone(BUZZER_PIN, 2000)
  digitalWrite(LED_PIN, HIGH);
  showMessage("feeding");

  feeder.write(SERVO_OPEN_ANGLE);   // mo cua hat
  delay(FEED_DURATION_MS);          // hat roi trong khoang thoi gian co dinh
  feeder.write(SERVO_CLOSE_ANGLE);  // dong cua hat

  delay(300);                       // de servo kip ve vi tri dong
  digitalWrite(BUZZER_PIN, LOW);    // neu dung tone(): noTone(BUZZER_PIN)
  digitalWrite(LED_PIN, LOW);
  lastMsg = "";
  lastFeedTime = millis();
}

void setup() {
  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(PIR_PIN, INPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  // LCD
  Wire.begin(LCD_SDA, LCD_SCL);
  lcd.init();
  lcd.backlight();
  showMessage("Khoi dong...");

  // Servo
  feeder.setPeriodHertz(50);
  feeder.attach(SERVO_PIN, 500, 2400);
  feeder.write(SERVO_CLOSE_ANGLE);

  delay(1000);
  showMessage("San sang");
  delay(1000);
  lastFeedTime = millis();
}

void loop() {
  // 1) Nut bam -> cho an ngay
  bool btn = digitalRead(BUTTON_PIN);
  if (lastButtonState == HIGH && btn == LOW) {
    delay(30);                      // chong doi
    if (digitalRead(BUTTON_PIN) == LOW) {
      feed();
    }
  }
  lastButtonState = btn;

  // 2) Du 1 phut -> cho an tu dong
  if (millis() - lastFeedTime >= FEED_INTERVAL_MS) {
    feed();
  }

  // 3) PIR phat hien vat/meo lai gan
  if (digitalRead(PIR_PIN) == HIGH) {
    showMessage("phat hien meo");
  } else {
    unsigned long remain = (FEED_INTERVAL_MS - (millis() - lastFeedTime)) / 1000;
    showMessage("Cho an tiep:", String(remain) + " s   ");
  }

  delay(50);
}