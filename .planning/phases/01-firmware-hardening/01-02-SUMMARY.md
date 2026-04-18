---
plan: 01-02
phase: 01-firmware-hardening
status: complete
completed: 2026-04-18
requirements:
  - FW-01
---

# Summary: WiFi Auto-Reconnect (FW-01)

## What Was Built

Ditambahkan WiFi auto-reconnect logic di awal `loop()`. Jika WiFi terputus saat runtime, firmware mendeteksi kondisi `WL_DISCONNECTED` dan mencoba `WiFi.reconnect()` setiap 30 detik sampai berhasil — tanpa perlu restart manual.

## Changes Made

| File | Change |
|------|--------|
| `firmware/src/main.cpp` | Added `lastReconnectAttempt` state variable + reconnect block di awal `loop()` |

## Implementation Details

- `WiFi.reconnect()` (bukan `WiFi.begin()` ulang) — lebih ringan, tidak reset WiFi stack
- Cooldown 30 detik: mencegah spam reconnect yang destabilisasi WiFi
- Max wait per attempt: 40 × 500ms = 20 detik
- Serial log: `[WIFI] Koneksi putus`, `[WIFI] Reconnect berhasil/gagal`
- Tidak ada `return` setelah gagal — loop tetap jalan, `millis()` akurat

## Verification Results

- `lastReconnectAttempt` deklarasi + 2 penggunaan di main.cpp ✓
- `WiFi.reconnect()` 1 call di dalam loop() ✓
- Reconnect block muncul SEBELUM `analogRead` ✓
- `sendAlert()` tidak diubah ✓
