// QuakeNotify firmware — direkonstruksi 2026-11-04 dari flash board ESP8266
// (sumber versi OLED tidak pernah di-commit; perilaku & pin dibaca dari biner).
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#ifdef ESP8266
  #include <ESP8266WiFi.h>
  #include <ESP8266HTTPClient.h>
  #include <WiFiClient.h>
#else
  #include <WiFi.h>
  #include <HTTPClient.h>
#endif

#include "config.h"  // WIFI_SSID, WIFI_PASSWORD, SERVER_URL

// ── Pin (ESP8266 NodeMCU) ────────────────────────────────────
#ifdef ESP8266
  #define PIN_SENSOR  A0   // sensor getar (ADC 0-1023)
  #define PIN_SDA     4    // D2
  #define PIN_SCL     5    // D1
  #define PIN_LED     2    // D4, LED onboard (aktif LOW)
  #define PIN_BUZZ    15   // D8: buzzer (di firmware lama disiapkan LOW; wajib LOW saat boot)
  #define PIN_MUTE    0    // D3: tombol FLASH di NodeMCU -> matikan bunyi
#else
  #define PIN_SENSOR  34
  #define PIN_SDA     21
  #define PIN_SCL     22
  #define PIN_LED     2
  #define PIN_BUZZ    25
  #define PIN_MUTE    0    // tombol BOOT
#endif

#define OLED_ADDR     0x3C
#define UNIT_NAME     "QuakeNotify-1"
#define CALIB_SAMPLES 100
#define COOLDOWN_MS   2000   // jeda minimal antar event
#define SAMPLE_MS     20     // 50 baca/detik; ESP8266: analogRead terlalu rapat bisa memutus WiFi
#define WINDOW_MS     300    // jendela anti alarm palsu
#define MIN_HITS      5      // dari ~15 sampel per jendela harus > threshold
#define PRINT_MS      100    // serial & OLED tidak perlu secepat sampling
#define BUZZ_HZ       2700   // nada buzzer; atur bila bunyi kurang nyaring
#define QUIET_MS      1000   // guncangan dianggap selesai setelah 1 dtk di bawah threshold
#define BUZZ_MAX_MS   8000   // batas bunyi per kejadian guncangan, lalu diam walau masih bergetar
// ADXL335 330 mV/g, A0 NodeMCU 3.3V/1023 -> ~102 angka per g. KALIBRASI: miringkan sensor 90 derajat,
// selisih raw = angka per g sebenarnya, isi di sini.
#define COUNTS_PER_G  102.3f

Adafruit_SSD1306 display(128, 64, &Wire, -1);
bool oledOk = false;

int threshold = 15;          // delta dari baseline (~100 angka = 1g); atur pakai '+' / '-'
int baseline  = 0;
int maxDelta  = 0;
int eventCount = 0;
unsigned long lastEvent = 0;
unsigned long lastReconnect = 0;
unsigned long windowStart = 0, lastPrint = 0;
int hits = 0, windowPeak = 0;
int eventPeak = 0;           // puncak delta sejak kiriman terakhir
bool shaking = false, muted = false, buzzOn = false;
unsigned long lastShake = 0, shakeStart = 0, holdUntil = 0;  // holdUntil: tahan bunyi untuk tes b

void oledMsg(const char* a, const char* b = "") {
  if (!oledOk) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);  display.println(a);
  display.setCursor(0, 16); display.println(b);
  display.display();
}

void scanI2C() {
  Serial.println("Scan I2C...");
  bool found = false;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { Serial.printf("  ditemukan 0x%02X\n", a); found = true; }
  }
  if (!found) Serial.println("  tidak ada perangkat I2C (cek SDA/SCL/VCC/GND)");
}

void connectWifi() {
  Serial.printf("Connecting to %s\n", WIFI_SSID);
  oledMsg("Connecting WiFi...", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) { delay(500); Serial.print("."); }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\nWiFi connected - IP: %s\n", WiFi.localIP().toString().c_str());
    oledMsg("WiFi connected", WiFi.localIP().toString().c_str());
  } else {
    // 1=SSID tak terlihat, 4/6=password salah / ditolak
    Serial.printf("\nWiFi gagal (status=%d) - lanjut tanpa WiFi (auto-reconnect aktif)\n", WiFi.status());
    int n = WiFi.scanNetworks();
    for (int i = 0; i < n; i++) Serial.printf("  scan: '%s' rssi=%d ch=%d\n", WiFi.SSID(i).c_str(), WiFi.RSSI(i), WiFi.channel(i));
    oledMsg("WiFi GAGAL", "lanjut offline");
  }
  delay(1000);
}

void calibrate() {
  oledMsg("Jangan disentuh!", "Kalibrasi...");
  long sum = 0;
  for (int i = 0; i < CALIB_SAMPLES; i++) { sum += analogRead(PIN_SENSOR); delay(10); }
  baseline = sum / CALIB_SAMPLES;
  maxDelta = 0;
  Serial.printf("Baseline = %d\n", baseline);
}

void sendAlert(int peak) {
  if (WiFi.status() != WL_CONNECTED) { Serial.println("[WARN] WiFi putus, alert tidak dikirim"); return; }
  String body = String("{\"unit\":\"") + UNIT_NAME + "\",\"timestamp\":" + millis() +
                ",\"peak_g\":" + String(peak / COUNTS_PER_G, 3) + "}";
  for (int attempt = 1; attempt <= 3; attempt++) {
    WiFiClient client;
    HTTPClient http;
    http.begin(client, SERVER_URL);
    http.addHeader("Content-Type", "application/json");
    int code = http.POST(body);
    http.end();
    if (code >= 200 && code < 300) { Serial.printf("[HTTP] POST OK (attempt %d/3) -> %d\n", attempt, code); return; }
    Serial.printf("[HTTP] POST gagal (attempt %d/3) -> %d\n", attempt, code);
    if (attempt < 3) delay(1000 << (attempt - 1));  // 1s, 2s
  }
  Serial.println("[HTTP] Alert tidak terkirim");
}

// Buzzer hanya bunyi selama guncangan > threshold (shaking) dan belum dibisukan.
// Pola: tit · tit · tit (100ms bunyi, 150ms jeda), lalu diam 1,2 dtk, berulang.
bool beepPattern(unsigned long t) {
  unsigned long c = t % 1950;
  return c < 750 && (c % 250) < 100;
}

void updateBuzz() {
  unsigned long t = millis() - shakeStart;
  bool on = shaking && !muted && t < BUZZ_MAX_MS && beepPattern(t);
  if (on != buzzOn) {
    buzzOn = on;
    if (on) tone(PIN_BUZZ, BUZZ_HZ); else { noTone(PIN_BUZZ); digitalWrite(PIN_BUZZ, LOW); }
  }
}

void checkMute() {
  if (shaking && !muted && digitalRead(PIN_MUTE) == LOW) { muted = true; Serial.println("[BUZZ] dibisukan (tombol FLASH)"); }
}

void triggerEvent(int delta) {
  eventCount++;
  lastEvent = millis();
  if (!shaking) { shaking = true; muted = false; shakeStart = millis(); }  // guncangan baru: buzzer aktif lagi
  lastShake = millis();
  digitalWrite(PIN_LED, LOW);
  updateBuzz();  // bunyi dulu, baru kirim (kirim bisa makan beberapa detik)
  Serial.printf(">>> GEMPA #%d delta=%d g=%.3f\n", eventCount, delta, delta / COUNTS_PER_G);
  oledMsg("!!! GEMPA !!!", (String("g=") + String(delta / COUNTS_PER_G, 2)).c_str());
  sendAlert(delta);
  digitalWrite(PIN_LED, HIGH);
}

void drawStatus(int raw, int delta) {
  if (!oledOk) return;
  display.clearDisplay();
  display.setCursor(0, 0);
  display.printf("Siaga %s\n", WiFi.status() == WL_CONNECTED ? " W:OK" : " W:--");
  display.printf("Raw:%d Base:%d\n", raw, baseline);
  display.printf("Dlt:%d Max:%d\n", delta, maxDelta);
  display.printf("Thr:%d Ev:%d\n", threshold, eventCount);
  display.display();
}

void handleSerial() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == 'c') calibrate();
  else if (c == '+') { threshold += 2; Serial.printf("THRESHOLD=%d\n", threshold); }
  else if (c == '-') { threshold = max(2, threshold - 2); Serial.printf("THRESHOLD=%d\n", threshold); }
  else if (c == 'r') { eventCount = 0; maxDelta = 0; Serial.println("Reset hitungan"); }
  else if (c == 't') { Serial.println("Tes pulsa manual"); triggerEvent(threshold + 1); }
  else if (c == 's') { Serial.println("Tes kirim alert ke server"); sendAlert(threshold + 1); }
  else if (c == 'b') { Serial.println("Tes buzzer"); shaking = true; muted = false; lastShake = lastEvent = shakeStart = millis(); holdUntil = millis() + 4000; }
  else if (c == 'm') { muted = true; Serial.println("[BUZZ] dibisukan"); }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(PIN_BUZZ, OUTPUT); digitalWrite(PIN_BUZZ, LOW);
  pinMode(PIN_MUTE, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT); digitalWrite(PIN_LED, HIGH);

  Wire.begin(PIN_SDA, PIN_SCL);
  scanI2C();
  oledOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  if (!oledOk) Serial.println("OLED TIDAK TERDETEKSI di 0x3C (coba 0x3D atau cek kabel)");
  else { display.setTextColor(SSD1306_WHITE); oledMsg("QuakeNotify", "Mode: ARM"); delay(1200); }

  connectWifi();
  calibrate();
  Serial.println("Siap. c=kalibrasi, +/- threshold, t=tes pulsa, s=tes kirim, b=tes buzzer, m=bisukan, r=reset");
}

void loop() {
  if (WiFi.status() != WL_CONNECTED && millis() - lastReconnect >= 30000UL) {
    lastReconnect = millis();
    WiFi.reconnect();  // non-blocking; status dicek di loop berikutnya
  }

  handleSerial();
  checkMute();
  updateBuzz();

  int raw = analogRead(PIN_SENSOR);
  int delta = abs(raw - baseline);
  if (delta > maxDelta) maxDelta = delta;
  if (delta > windowPeak) windowPeak = delta;
  if (delta > threshold) hits++;

  if (delta > eventPeak) eventPeak = delta;

  // ponytail: jendela tetap 300ms (bukan sliding); cukup untuk bedakan ketukan vs guncangan
  if (millis() - windowStart >= WINDOW_MS) {
    if (hits >= MIN_HITS) {
      lastShake = millis();
      // kirim saat mulai bergetar, lalu tiap COOLDOWN_MS selama masih bergetar
      if (!shaking || millis() - lastEvent > COOLDOWN_MS) { triggerEvent(eventPeak); eventPeak = 0; }
    } else if (!shaking) {
      eventPeak = 0;  // puncak hanya dihitung selama/menjelang guncangan
    }
    if (shaking && millis() - lastShake > QUIET_MS && (long)(millis() - holdUntil) > 0) { shaking = false; Serial.println("[BUZZ] guncangan reda"); }
    windowStart = millis();
    hits = 0;
  }

  if (millis() - lastPrint >= PRINT_MS) {
    lastPrint = millis();
    Serial.printf("raw:%d,base:%d,delta:%d\n", raw, baseline, windowPeak);  // format Serial Plotter
    drawStatus(raw, windowPeak);
    windowPeak = 0;
  }
  delay(SAMPLE_MS);
}
