---
plan: 01-01
phase: 01-firmware-hardening
status: complete
completed: 2026-04-18
requirements:
  - INST-03
---

# Summary: Config Separation (INST-03)

## What Was Built

Konfigurasi WiFi dan server URL dipisah dari `main.cpp` ke `firmware/src/config.h` yang di-gitignore. Developer kini cukup edit satu file tanpa menyentuh source code utama.

## Changes Made

| File | Change |
|------|--------|
| `firmware/src/config.h` | Created — berisi WIFI_SSID, WIFI_PASSWORD, SERVER_URL (di-gitignore) |
| `firmware/src/config.h.example` | Created — template dengan placeholder, ter-commit |
| `firmware/src/main.cpp` | Removed 3 hardcoded const char*, replaced with `#include "config.h"` |
| `.gitignore` | Added `firmware/src/config.h` entry |

## Verification Results

- `grep "firmware/src/config.h" .gitignore` → ✓ ada
- `grep '#include "config.h"' firmware/src/main.cpp` → ✓ ada
- `grep 'const char\* WIFI_SSID' firmware/src/main.cpp` → ✓ tidak ada (dipindah ke config.h)
- `config.h.example` hanya berisi placeholder, tidak ada credentials nyata

## Decisions

- Dipilih config.h approach (bukan captive portal/LittleFS) karena lebih sederhana untuk use case ini: developer flash sekali, non-tech hanya jalankan Docker server
