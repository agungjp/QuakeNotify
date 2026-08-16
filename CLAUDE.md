# CLAUDE.md

**Bahasa: Indonesia default.**

## Apa Ini

QuakeNotify — sistem monitoring gempa IoT: sensor getar mekanik → buzzer → ESP32/ESP8266 baca GPIO → HTTP POST ke server → server (FastAPI) simpan event + broadcast WebSocket ke dashboard + kirim notifikasi WhatsApp via Waha. Target akhir: non-tech user di Windows (Docker Desktop), dev sehari-hari di macOS.

## Stack & Struktur

- `firmware/` — C++/Arduino via PlatformIO, dua target: `esp32dev` dan `esp8266` (nodemcuv2)
- `server/` — Python 3.12, FastAPI + uvicorn, SQLite raw tanpa ORM (`database.py`)
- `web/index.html` — single file, Alpine.js + Tailwind CDN, tanpa build step
- `waha` container (`devlikeapro/waha`) — WhatsApp gateway
- `.planning/` — GSD planning (`PROJECT.md`, `ROADMAP.md`, `STATE.md`, `codebase/*`). **Baca `.planning/STATE.md` untuk status deploy/kerja terkini** — jangan andalkan CLAUDE.md ini untuk itu, cepat basi.

## Commands

### Firmware
```bash
cd firmware
pio run                        # compile (default env esp32dev)
pio run -e esp8266              # compile board lain
pio run --target upload
pio device monitor
```
Config WiFi/server URL: copy `firmware/src/config.h.example` → `config.h` (gitignored — isi kredensial WiFi asli sebelum upload, hilang tiap clone baru).

### Server + Dashboard
```bash
docker compose up -d           # server (8000) + waha (3000)
docker compose up --build -d   # setelah ubah server/
docker compose logs -f server
docker compose down
```
Test alert manual:
```bash
curl -X POST http://localhost:8000/api/alert -H "Content-Type: application/json" -d '{"unit":"QuakeNotify-1"}'
```

## Arsitektur

```
Sensor getar → buzzer (~0.7V) → ESP32/ESP8266 GPIO → POST /api/alert
  → FastAPI simpan ke SQLite (events) → broadcast WebSocket /ws (dashboard)
  → POST ke Waha /api/sendText per recipient (personal + group)
```

- `server/main.py` — semua route FastAPI + logic kirim WA + WS manager dalam satu file, tanpa service layer.
- `server/database.py` — wrapper SQLite tipis, 2 tabel (`events`, `recipients`), tiap fungsi buka koneksi sendiri (no pooling — cukup di skala ini).
- `web/index.html` — Alpine.js `app()`, WS auto-reconnect 3s, seismograph via Canvas.

### Endpoint server (real, dari `main.py`)
`POST /api/alert` · `GET/POST /api/recipients`, `DELETE /api/recipients/{id}` · `GET /api/events` · `GET /api/waha/status` · `GET /api/groups/search?q=` · `POST /api/groups/join` · `POST /api/test` (kirim WA test ke semua recipient) · `WS /ws`.

## Konvensi

- Python: `snake_case`, verb-prefix (`get_/add_/delete_/init_/build_`); semua fungsi DB return `dict`/`list[dict]`, bukan `sqlite3.Row` mentah.
- Firmware: `camelCase`, sengaja cuma dua fungsi utama (`connectWifi`, `sendAlert`) — state global, idiom Arduino.
- Frontend: `camelCase`, semua state di satu objek Alpine `app()`.
- Error handling di mana-mana: `try/except Exception` broad + `print()` log berprefix (`[WA]`, `[GROUPS]`, `[WARN]`) — tidak ada retry logic (WA gagal kirim, WiFi gagal connect → silent continue, lanjut ke berikutnya).

## Gotcha

- **Buzzer output ~0.7V, GPIO ESP butuh min ~2.5V untuk baca HIGH** — wajib voltage divider/transistor di depan pin sensor, kalau tidak trigger tidak pernah terdeteksi.
- **Image Waha beda per platform**: `devlikeapro/waha:noweb-arm` untuk Apple Silicon (dev), `devlikeapro/waha:noweb` untuk Windows x86_64 (target user) — dua opsi ada sebagai komentar di `docker-compose.yml`, pastikan image yang aktif cocok sebelum `docker compose up` di mesin baru.
- **`WA_COOLDOWN` hardcoded `0`** di `main.py` (cooldown pernah ada, dihapus commit `48ec7b1`) — tiap alert langsung fan-out WA ke semua recipient tanpa throttle.
- Data persisten (`./data/*.db`, `./waha-data/`) di-gitignore — sesi WA (perlu scan QR ulang) & history event hilang kalau folder ini dihapus atau tidak ikut ter-volume-mount.

## Workflow

Project ini pakai GSD (`.planning/`) untuk planning & state tracking. Cek `.planning/STATE.md` (posisi kerja) dan `.planning/PROJECT.md` (requirement aktif) sebelum mulai. Entry point kerja: `/gsd-quick` (fix kecil/ad-hoc), `/gsd-debug` (investigasi bug), `/gsd-execute-phase` (kerja terencana).
