// QuakeNotify firmware — direkonstruksi 2026-11-04 dari flash board ESP8266
// (sumber versi OLED tidak pernah di-commit; perilaku & pin dibaca dari biner).
#include <Arduino.h>
#include <Adafruit_GFX.h>
#ifdef ESP8266
  #include <Wire.h>
  #include <Adafruit_SSD1306.h>
  #include <ESP8266WiFi.h>
  #include <ESP8266HTTPClient.h>
  #include <WiFiClient.h>
#else
  #include <SPI.h>
  #include <Adafruit_ST7789.h>
  #include <WiFi.h>
  #include <HTTPClient.h>
#endif

#include "config.h"  // WIFI_SSID, WIFI_PASSWORD, SERVER_URL

// ── Pin (ESP8266 NodeMCU) ────────────────────────────────────
#ifdef ESP8266
  #define PIN_SDA     4    // D2
  #define PIN_SCL     5    // D1
  #define PIN_LED     2    // D4, LED onboard (aktif LOW)
  #define PIN_BUZZ    15   // D8: buzzer (di firmware lama disiapkan LOW; wajib LOW saat boot)
  #define PIN_MUTE    0    // D3: tombol FLASH di NodeMCU -> matikan bunyi
  #define LED_ON      LOW
  #define LED_OFF     HIGH
  #define N_AXIS      1
  static const uint8_t AXIS_PIN[N_AXIS] = {A0};
  #define OVERSAMPLE  1
  #define THRESHOLD_DEFAULT 15
#else
  // ESP32 + ADXL335 3 sumbu + ST7789 240x240 SPI; rangkaian lengkap: WIRING.md
  #define PIN_LED     27
  #define PIN_BUZZ    25   // lewat transistor NPN
  #define PIN_MUTE    0    // tombol BOOT
  #define PIN_TFT_DC  16
  #define PIN_TFT_RST 4
  #define PIN_TFT_CS  -1   // modul 1.3" umumnya tanpa CS (SPI mode 3)
  #define LED_ON      HIGH
  #define LED_OFF     LOW
  #define N_AXIS      3
  static const uint8_t AXIS_PIN[N_AXIS] = {34, 35, 32};  // X, Y, Z (ADC1)
  #define OVERSAMPLE  4
  #define THRESHOLD_DEFAULT 60   // ADC 12-bit: ~4x lebih halus dari ESP8266
#endif

#ifdef ESP8266
#define OLED_ADDR     0x3C
#endif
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
// ADXL335 330 mV/g pada 3,3V. ESP8266 A0 10-bit -> ~102 angka/g; ESP32 12-bit -> ~409 angka/g.
// KALIBRASI: miringkan sensor 90 derajat, selisih raw = angka per g sebenarnya, isi di sini.
#ifdef ESP8266
#define COUNTS_PER_G  102.3f
#else
#define COUNTS_PER_G  409.5f
#endif

#ifdef ESP8266
Adafruit_SSD1306 display(128, 64, &Wire, -1);
#else
Adafruit_ST7789 display(PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);
#endif
bool oledOk = false;

int threshold = THRESHOLD_DEFAULT;  // delta dari baseline; atur pakai '+' / '-'
int baseAxis[N_AXIS] = {0};         // baseline tiap sumbu
int axisRaw[N_AXIS]  = {0};         // bacaan terakhir tiap sumbu
float baseF[N_AXIS]  = {0};         // baseline berjalan (ikut menggeser pelan saat tenang)
#define READING_MS    250           // dashboard cukup 4 bacaan/detik; kirim lebih rapat membuat sampling tersendat
unsigned long lastReadingSent = 0;
#define BASE_ALPHA    0.08f         // per jendela 300 ms: ~4 detik untuk menyusul geseran
#define STILL_RANGE   40            // selisih puncak-ke-puncak tiap sumbu (hitungan) yang dianggap diam
int wMin[N_AXIS] = {4095}, wMax[N_AXIS] = {0}, wN = 0;
long wSum[N_AXIS] = {0};
int baseline  = 0;                  // dipakai tampilan: baseline sumbu pertama
int maxDelta  = 0;
int eventCount = 0;
unsigned long lastEvent = 0;
unsigned long lastReconnect = 0;
unsigned long windowStart = 0, lastPrint = 0;
int hits = 0, windowPeak = 0;
int eventPeak = 0;           // puncak delta sejak kiriman terakhir
uint16_t lastBg = 0xFFFF;  // warna latar ST7789 terakhir
bool shaking = false, muted = false, buzzOn = false;
unsigned long lastShake = 0, shakeStart = 0, holdUntil = 0;  // holdUntil: tahan bunyi untuk tes b

// Layar: SSD1306 (ESP8266) atau ST7789 (ESP32), disatukan di tiga fungsi kecil.
void lcdClear() {
#ifdef ESP8266
  display.clearDisplay();
#else
  display.fillScreen(ST77XX_BLACK);
#endif
}
void lcdShow() {
#ifdef ESP8266
  display.display();
#endif
}

void oledMsg(const char* a, const char* b = "") {
  if (!oledOk) return;
  lcdClear();
#ifdef ESP8266
  display.setTextSize(1);
  display.setCursor(0, 0);  display.println(a);
  display.setCursor(0, 16); display.println(b);
#else
  display.setTextSize(2);
  display.setCursor(0, 0);   display.println(a);
  display.setCursor(0, 60);  display.println(b);
#endif
  lcdShow();
}

// Baca satu sumbu, dirata-rata OVERSAMPLE kali untuk meredam noise ADC
int readAxis(int i) {
  long s = 0;
  for (int k = 0; k < OVERSAMPLE; k++) s += analogRead(AXIS_PIN[i]);
  return s / OVERSAMPLE;
}

// Delta = besar vektor selisih semua sumbu dari baseline (N_AXIS=1 -> |selisih|)
int readDelta() {
  float sq = 0;
  for (int i = 0; i < N_AXIS; i++) {
    axisRaw[i] = readAxis(i);
    float d = axisRaw[i] - baseAxis[i];
    sq += d * d;
  }
  return (int)(sqrtf(sq) + 0.5f);
}

#ifdef ESP8266
void scanI2C() {
  Serial.println("Scan I2C...");
  bool found = false;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { Serial.printf("  ditemukan 0x%02X\n", a); found = true; }
  }
  if (!found) Serial.println("  tidak ada perangkat I2C (cek SDA/SCL/VCC/GND)");
}
#endif

void connectWifi() {
  Serial.printf("Connecting to %s\n", WIFI_SSID);
  oledMsg("Connecting WiFi...", WIFI_SSID);
  WiFi.mode(WIFI_STA);
#ifndef ESP8266
  WiFi.setSleep(false);  // modem sleep membuat tegangan 3V3 naik-turun; sensor ADXL335 ikut bergeser
#endif
  WiFi.disconnect();
  delay(100);
  int found = WiFi.scanNetworks();  // diagnosa: jaringan apa yang terlihat ESP (hanya 2.4 GHz)
  Serial.printf("Scan: %d jaringan\n", found);
  for (int i = 0; i < found && i < 15; i++) Serial.printf("  scan: '%s' rssi=%d ch=%d\n", WiFi.SSID(i).c_str(), WiFi.RSSI(i), WiFi.channel(i));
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
  long sum[N_AXIS] = {0};
  for (int n = 0; n < CALIB_SAMPLES; n++) {
    for (int i = 0; i < N_AXIS; i++) sum[i] += readAxis(i);
    delay(10);
  }
  for (int i = 0; i < N_AXIS; i++) { baseAxis[i] = sum[i] / CALIB_SAMPLES; Serial.printf("Baseline[%d] = %d\n", i, baseAxis[i]); }
  for (int i = 0; i < N_AXIS; i++) { baseF[i] = baseAxis[i]; wMin[i] = 4095; wMax[i] = 0; wSum[i] = 0; }
  wN = 0;
  baseline = baseAxis[0];
  maxDelta = 0;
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

// Bacaan mentah ke dashboard (kalibrasi). Sekali coba, timeout pendek agar sampling tidak tersendat.
void sendReading(int delta) {
  if (WiFi.status() != WL_CONNECTED) return;
  String url = SERVER_URL;
  url.replace("/api/alert", "/api/reading");
  int y = axisRaw[N_AXIS > 1 ? 1 : 0], z = axisRaw[N_AXIS > 1 ? 2 : 0];
  String body = String("{\"unit\":\"") + UNIT_NAME + "\",\"x\":" + axisRaw[0] + ",\"y\":" + y + ",\"z\":" + z +
                ",\"delta\":" + delta + ",\"thr\":" + threshold + ",\"base\":[" + baseAxis[0] + "," +
                baseAxis[N_AXIS > 1 ? 1 : 0] + "," + baseAxis[N_AXIS > 1 ? 2 : 0] + "]}";
  static WiFiClient client;
  static HTTPClient http;
  static String lastUrl;
  if (url != lastUrl) { http.end(); http.setReuse(true); http.setTimeout(200); http.begin(client, url); lastUrl = url; }
  http.addHeader("Content-Type", "application/json");
  if (http.POST(body) < 0) { http.end(); lastUrl = ""; }   // sambungan putus: bangun ulang di kiriman berikut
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
  // LED berkedip ~3x per detik selama bergetar, tetap menyala saat dibisukan
  digitalWrite(PIN_LED, (shaking && ((millis() / 160) % 2 == 0)) ? LED_ON : LED_OFF);
}

void checkMute() {
  if (shaking && !muted && digitalRead(PIN_MUTE) == LOW) { muted = true; Serial.println("[BUZZ] dibisukan (tombol FLASH)"); }
}

void triggerEvent(int delta) {
  eventCount++;
  lastEvent = millis();
  if (!shaking) { shaking = true; muted = false; shakeStart = millis(); }  // guncangan baru: buzzer aktif lagi
  lastShake = millis();
  updateBuzz();  // bunyi dulu, baru kirim (kirim bisa makan beberapa detik)
  Serial.printf(">>> GEMPA #%d delta=%d g=%.3f\n", eventCount, delta, delta / COUNTS_PER_G);
  oledMsg("!!! GEMPA !!!", (String("g=") + String(delta / COUNTS_PER_G, 2)).c_str());
  sendAlert(delta);
}

void drawStatus(int delta) {
  if (!oledOk) return;
#ifdef ESP8266
  lcdClear();
  display.setCursor(0, 0);
  display.printf("Siaga %s\n", WiFi.status() == WL_CONNECTED ? " W:OK" : " W:--");
  display.printf("Raw:%d Base:%d\n", axisRaw[0], baseline);
  display.printf("Dlt:%d Max:%d\n", delta, maxDelta);
  display.printf("Thr:%d Ev:%d\n", threshold, eventCount);
  lcdShow();
#else
  // timpa teks dengan latar (tanpa clear) supaya tidak berkedip
  uint16_t bg = shaking ? ST77XX_RED : ST77XX_BLACK;
  if (bg != lastBg) { display.fillScreen(bg); lastBg = bg; }
  display.setTextSize(3);
  display.setTextColor(ST77XX_WHITE, bg);
  display.setCursor(0, 8);   display.printf("%-9s", shaking ? "GEMPA!" : "SIAGA");
  display.setTextSize(2);
  display.setCursor(0, 60);  display.printf("WiFi %-8s", WiFi.status() == WL_CONNECTED ? "OK" : "putus");
  display.setCursor(0, 90);  display.printf("g   %6.3f  ", delta / COUNTS_PER_G);
  display.setCursor(0, 120); display.printf("Max %6.3f  ", maxDelta / COUNTS_PER_G);
  display.setCursor(0, 150); display.printf("Thr %-5d Ev %-4d", threshold, eventCount);
  display.setCursor(0, 180); display.printf("X%-5dY%-5dZ%-5d", axisRaw[0], axisRaw[1], axisRaw[2]);
#endif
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
  pinMode(PIN_LED, OUTPUT); digitalWrite(PIN_LED, LED_OFF);

#ifdef ESP8266
  Wire.begin(PIN_SDA, PIN_SCL);
  scanI2C();
  oledOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  if (!oledOk) Serial.println("OLED TIDAK TERDETEKSI di 0x3C (coba 0x3D atau cek kabel)");
  else { display.setTextColor(SSD1306_WHITE); oledMsg("QuakeNotify", "Mode: ARM"); delay(1200); }
#else
  display.init(240, 240, SPI_MODE3);  // SPI mode 3 untuk modul tanpa pin CS
  oledOk = true;                      // ST7789 tidak punya jalur baca; salah kabel = layar kosong
  display.setTextColor(ST77XX_WHITE);
  oledMsg("QuakeNotify", "Mode: ARM"); delay(1200);
#endif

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

  int delta = readDelta();
  for (int i = 0; i < N_AXIS; i++) {
    if (axisRaw[i] < wMin[i]) wMin[i] = axisRaw[i];
    if (axisRaw[i] > wMax[i]) wMax[i] = axisRaw[i];
    wSum[i] += axisRaw[i];
  }
  wN++;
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
    // jendela diam (tiap sumbu bergerak < STILL_RANGE): baseline bergeser pelan ke rata-rata jendela.
    // Ini mengikuti geseran tegangan (mis. saat WiFi mengirim) tanpa menyerap guncangan.
    bool still = wN > 0;
    for (int i = 0; i < N_AXIS && still; i++) if (wMax[i] - wMin[i] >= STILL_RANGE) still = false;
    if (still) for (int i = 0; i < N_AXIS; i++) { baseF[i] += (wSum[i] / (float)wN - baseF[i]) * BASE_ALPHA; baseAxis[i] = (int)(baseF[i] + 0.5f); }
    for (int i = 0; i < N_AXIS; i++) { wMin[i] = 4095; wMax[i] = 0; wSum[i] = 0; }
    wN = 0;
    windowStart = millis();
    hits = 0;
  }

  if (millis() - lastPrint >= PRINT_MS) {
    lastPrint = millis();
    Serial.printf("x:%d,y:%d,z:%d,delta:%d\n", axisRaw[0], axisRaw[N_AXIS > 1 ? 1 : 0], axisRaw[N_AXIS > 1 ? 2 : 0], windowPeak);  // format Serial Plotter
    drawStatus(windowPeak);
    if (millis() - lastReadingSent >= READING_MS) { lastReadingSent = millis(); sendReading(windowPeak); }
    windowPeak = 0;
  }
  delay(SAMPLE_MS);
}
