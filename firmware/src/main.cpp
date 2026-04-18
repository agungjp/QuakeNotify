#include <Arduino.h>
#ifdef ESP8266
  #include <ESP8266WiFi.h>
  #include <ESP8266HTTPClient.h>
  #include <WiFiClient.h>
#else
  #include <WiFi.h>
  #include <HTTPClient.h>
#endif
#include <ArduinoJson.h>

// ── Konfigurasi ──────────────────────────────────────────────
// WiFi SSID, password, dan SERVER_URL ada di firmware/src/config.h
// Salin config.h.example ke config.h dan isi nilainya sebelum build.
#include "config.h"

#ifdef ESP8266
  #define PIN_BUZZER    A0   // ESP8266 hanya punya 1 ADC pin (A0), max 1V
  #define ADC_THRESHOLD 300  // 0-1023, tuned untuk buzzer ~0.7V
#else
  #define PIN_BUZZER    34   // GPIO 34 — input only, ADC1_CH6
  #define ADC_THRESHOLD 800  // 0-4095
#endif

#define DEBOUNCE_MS   2000
#define CONFIRM_COUNT 3

// ── State ────────────────────────────────────────────────────
bool lastState        = false;
unsigned long lastTrigger = 0;
int confirmCount      = 0;
unsigned long lastReconnectAttempt = 0;  // cooldown reconnect 30 detik

// ── Fungsi ───────────────────────────────────────────────────
void connectWifi() {
  Serial.printf("Connecting to %s\n", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);
  delay(100);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 40) {
    delay(500);
    Serial.print(".");
    tries++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\nWiFi connected — IP: %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("\nWiFi gagal — lanjut tanpa WiFi");
  }
}

void sendAlert() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[WARN] WiFi disconnected, skip send");
    return;
  }

  JsonDocument doc;
  doc["unit"]      = "QuakeNotify-1";
  doc["timestamp"] = millis();
  String body;
  serializeJson(doc, body);

  const int MAX_RETRY  = 3;
  const int BACKOFF_MS = 1000; // backoff: 1s, 2s, 4s (× 2^(attempt-1))

  for (int attempt = 1; attempt <= MAX_RETRY; attempt++) {
    #ifdef ESP8266
      WiFiClient client;
      HTTPClient http;
      http.begin(client, SERVER_URL);
    #else
      HTTPClient http;
      http.begin(SERVER_URL);
    #endif

    http.addHeader("Content-Type", "application/json");
    int code = http.POST(body);
    http.end();

    if (code >= 200 && code < 300) {
      Serial.printf("[HTTP] POST OK (attempt %d/%d) → %d\n", attempt, MAX_RETRY, code);
      return;
    }

    Serial.printf("[HTTP] POST gagal (attempt %d/%d) → %d\n", attempt, MAX_RETRY, code);

    if (attempt < MAX_RETRY) {
      int wait = BACKOFF_MS * (1 << (attempt - 1)); // 1000ms, 2000ms, 4000ms
      Serial.printf("[HTTP] Retry dalam %d ms...\n", wait);
      delay(wait);
    }
  }

  Serial.printf("[HTTP] Gagal setelah %d attempt — alert tidak terkirim\n", MAX_RETRY);
}

// ── Setup & Loop ─────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  connectWifi();
  Serial.println("QuakeNotify ready.");
}

void loop() {
  // WiFi auto-reconnect — cek setiap 30 detik jika putus
  if (WiFi.status() != WL_CONNECTED) {
    unsigned long now = millis();
    if (now - lastReconnectAttempt >= 30000UL) {
      lastReconnectAttempt = now;
      Serial.println("[WIFI] Koneksi putus — mencoba reconnect...");
      WiFi.reconnect();
      int tries = 0;
      while (WiFi.status() != WL_CONNECTED && tries < 40) {
        delay(500);
        tries++;
      }
      if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("[WIFI] Reconnect berhasil — IP: %s\n", WiFi.localIP().toString().c_str());
      } else {
        Serial.println("[WIFI] Reconnect gagal — coba lagi dalam 30 detik");
      }
    }
  }

  int raw = analogRead(PIN_BUZZER);
  bool state = (raw > ADC_THRESHOLD);
  Serial.printf("[ADC] raw=%d active=%d confirm=%d\n", raw, state, confirmCount);

  if (state) {
    confirmCount++;
  } else {
    confirmCount = 0;
  }

  if (confirmCount >= CONFIRM_COUNT && lastState == false) {
    unsigned long now = millis();
    if (now - lastTrigger > DEBOUNCE_MS) {
      lastTrigger = now;
      lastState = true;
      Serial.println("[ALERT] Buzzer detected!");
      sendAlert();
    }
  }

  if (!state) lastState = false;
  delay(50);
}
