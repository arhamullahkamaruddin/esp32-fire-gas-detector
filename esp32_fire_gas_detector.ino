#define BLYNK_TEMPLATE_ID "TMPL67lIfn5nK"
#define BLYNK_TEMPLATE_NAME "Gas Detector"
#define BLYNK_AUTH_TOKEN "bK4IAYqCwtzn1EVk6B15O1Dq0bYa4ZYj"

// ===== LIBRARY =====
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===== WIFI =====
char ssid[] = "KELAS PANAS BANGET WOII";
char pass[] = "00000000";

// ===== TELEGRAM =====
String botToken = "8753998713:AAHHgtf5BHgri1iX3Mtne-HMPPxYtwg7UoE";
String chatID = "7416367117";
WiFiClientSecure client;

// ===== LCD =====
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ===== PIN =====
#define MQ2_PIN 34
#define BUZZER 25
#define LED_HIJAU 26
#define LED_MERAH 27

// ===== BATAS =====
int aman = 650;
int waspada = 700;

// ===== TIMER =====
BlynkTimer timer;

// ===== TIMER NOTIF =====
unsigned long lastWaspadaTime = 0;
unsigned long lastBahayaTime = 0;
const long interval = 30000;

// ===== BUZZER =====
unsigned long lastBuzzTime = 0;
bool buzzerState = false;

// ===== TELEGRAM =====
void kirimPesan(String text) {
  if (client.connect("api.telegram.org", 443)) {
    String url = "/bot" + botToken + "/sendMessage?chat_id=" + chatID + "&text=" + text;
    client.print(String("GET ") + url + " HTTP/1.1\r\nHost: api.telegram.org\r\nConnection: close\r\n\r\n");
  }
}

// ===== LOGIKA =====
void sendData() {
  int gasValue = analogRead(MQ2_PIN);
  Serial.println(gasValue);

  // Blynk
  Blynk.virtualWrite(V0, gasValue);

  // LCD
  lcd.setCursor(0, 0);
  lcd.print("Gas: ");
  lcd.print(gasValue);
  lcd.print("   ");

  unsigned long now = millis();

  // ================= AMAN =================
  if (gasValue < aman) {
    lcd.setCursor(0, 1);
    lcd.print("AMAN           ");

    digitalWrite(LED_HIJAU, HIGH);
    digitalWrite(LED_MERAH, LOW);
    noTone(BUZZER);

    lastWaspadaTime = 0;
    lastBahayaTime = 0;
  }

  // ================= WASPADA =================
  else if (gasValue < waspada) {
    lcd.setCursor(0, 1);
    lcd.print("WASPADA        ");

    digitalWrite(LED_HIJAU, LOW);
    digitalWrite(LED_MERAH, HIGH);

    // buzzer putus-putus
    if (millis() - lastBuzzTime > 500) {
      lastBuzzTime = millis();
      buzzerState = !buzzerState;

      if (buzzerState) tone(BUZZER, 1000);
      else noTone(BUZZER);
    }

    // reset bahaya
    lastBahayaTime = 0;

    // notif langsung
    if (lastWaspadaTime == 0) {
      kirimPesan("⚠️ Gas mulai meningkat!");
      Blynk.logEvent("gas_warning", "Gas meningkat!");
      lastWaspadaTime = now;
    }

    // notif tiap 30 detik
    else if (now - lastWaspadaTime >= interval) {
      kirimPesan("⚠️ Gas masih meningkat!");
      Blynk.logEvent("gas_warning", "Gas masih meningkat!");
      lastWaspadaTime = now;
    }
  }

  // ================= BAHAYA =================
  else {
    lcd.setCursor(0, 1);
    lcd.print("BAHAYA!!!      ");

    digitalWrite(LED_HIJAU, LOW);
    digitalWrite(LED_MERAH, HIGH);

    tone(BUZZER, 1500); // bunyi terus

    // reset waspada
    lastWaspadaTime = 0;

    // notif langsung
    if (lastBahayaTime == 0) {
      kirimPesan("🔥 BAHAYA! Gas terdeteksi!");
      Blynk.logEvent("gas_danger", "Gas tinggi!");
      lastBahayaTime = now;
    }

    // notif tiap 30 detik
    else if (now - lastBahayaTime >= interval) {
      kirimPesan("🔥 BAHAYA! Gas masih tinggi!");
      Blynk.logEvent("gas_danger", "Gas masih tinggi!");
      lastBahayaTime = now;
    }
  }
}

// ===== SETUP =====
void setup() {
  Serial.begin(115200);

  pinMode(BUZZER, OUTPUT);
  pinMode(LED_HIJAU, OUTPUT);
  pinMode(LED_MERAH, OUTPUT);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0,0);
  lcd.print("Gas Detector");
  delay(2000);
  lcd.clear();

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  client.setInsecure();

  timer.setInterval(500L, sendData);

  kirimPesan("🔥 Alat Gas Aktif!");
}

// ===== LOOP =====
void loop() {
  Blynk.run();
  timer.run();
}
