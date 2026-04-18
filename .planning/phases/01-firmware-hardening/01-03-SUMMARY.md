---
plan: 01-03
phase: 01-firmware-hardening
status: complete
completed: 2026-04-18
requirements:
  - FW-02
---

# Summary: HTTP Retry with Backoff (FW-02)

## What Was Built

`sendAlert()` direfactor dengan retry loop 3x dan exponential backoff (1s/2s/4s). Alert tidak hilang karena satu HTTP POST yang gagal — firmware mencoba ulang secara otomatis.

## Changes Made

| File | Change |
|------|--------|
| `firmware/src/main.cpp` | Refactored `sendAlert()` — added retry loop, moved JsonDocument before loop, http.end() inside loop |

## Implementation Details

- `JsonDocument` dibuat sekali sebelum loop (hemat RAM ESP8266)
- `HTTPClient` dideklarasi di dalam loop — scope ensures `http.end()` per iteration
- Backoff via bit-shift: `BACKOFF_MS * (1 << (attempt-1))` → 1000ms, 2000ms, 4000ms
- Sukses (2xx) → `return` langsung, stop retry
- Gagal (non-2xx atau koneksi error) → retry sampai MAX_RETRY=3
- Log setiap attempt: `[HTTP] POST OK/gagal (attempt N/3) → code`

## Verification Results

- `for (int attempt = 1` ada di sendAlert() ✓
- `MAX_RETRY` dipakai 4 kali (deklarasi + loop + 2 log) ✓
- `1 << (attempt - 1)` backoff bit-shift ✓
- `http.end()` di dalam loop (baris 81) ✓
- `JsonDocument doc` sebelum for loop ✓
