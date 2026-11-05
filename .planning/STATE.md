---
gsd_state_version: 1.0
milestone: v1.0
milestone_name: milestone
status: complete
stopped_at: Sesi 2026-11-04/05 ditutup — firmware OLED+buzzer, skala MMI/SR, peta BMKG, halaman Doc, WA aktif
last_updated: "2026-11-05"
last_activity: 2026-11-05 -- Push 4 commit (firmware, server, web, tools); sistem jalan di Mac client
progress:
  total_phases: 3
  completed_phases: 3
  total_plans: 9
  completed_plans: 9
  percent: 100
---

# Project State

## Project Reference

See: .planning/PROJECT.md (updated 2026-04-18)

**Core value:** Alert WhatsApp terkirim setiap kali sensor getar aktif — tanpa putus, tanpa perlu intervensi manual
**Current focus:** Jalan di Mac client lewat hotspot iPhone "RA"; berikutnya pindah ke ESP32 3 sumbu

> Kredensial (WiFi, login Waha) TIDAK ditulis di sini — repo publik. WiFi ada di Keychain ("wifi ra") dan `firmware/src/config.h` (gitignored).

## Current Position

Phase: DEPLOYED (post-milestone)
Status: Running di Mac client via Docker, ESP8266 kirim lewat WiFi
Last activity: 2026-11-05 -- 4 commit di-push (3b38b2a, c1757f9, 43fc352, 91b24d8)

## Deployment State (2026-11-05)

**Jaringan:** hotspot iPhone "RA" (2.4 GHz, Maximize Compatibility ON). IP berubah-ubah — cek ulang tiap sesi.
- Laptop dev: 172.20.10.14 · ESP8266: 172.20.10.4 · Mac client: 172.20.10.12

**Mac client:**
- SSH: `ssh nw@172.20.10.12` (key pegagan@ajp-mac di authorized_keys)
- Repo: `~/QuakeNotify` — disalin manual (bukan git clone); update = salin berkas + `docker compose build --no-cache server && docker compose up -d`
- Docker: server :8000 (dashboard `/`, dokumentasi `/docs.html`), waha :3000
- Waha image `devlikeapro/waha:noweb-arm` 2026.10.1 (2026.4.2 gagal registrasi); sesi `default` WORKING setelah scan QR ulang 2026-11-04
- WA recipient: grup "Quake Notify"
- Mac client gampang tidur → Wi-Fi lepas. `caffeinate -dims -t 7200` hanya 2 jam; perlu matikan sleep di System Settings
- Backup sebelum sesi ini: `server/*.bak-20261104`, `web/index.html.bak-20261104`, `/tmp/waha-data.bak-20261104`

**ESP8266 (NodeMCU, CH340):**
- Port dev: `/dev/cu.usbserial-110`, `pio run -e esp8266 --target upload`
- Pin: ADXL335 1 sumbu → A0 · OLED SSD1306 I2C 0x3C SDA D2/SCL D1 · LED GPIO2 · buzzer D8 (GPIO15) · tombol FLASH GPIO0 = bisukan
- threshold 15 count, window 300 ms / min 5 hit, cooldown 2 s, COUNTS_PER_G 102.3 (belum dikalibrasi)
- Perintah serial: c kalibrasi, +/- threshold, r reset, t kirim test, s status, b uji buzzer 4 s, m bisu
- SERVER_URL → `http://172.20.10.12:8000/api/alert`, kirim `peak_g`

## Accumulated Context

### Decisions

- Sementara tetap ESP8266 1 sumbu; nanti beli ESP32 untuk X/Y/Z (owner 2026-11-04)
- Skala: g → PGA → MMI (Wald 1999) → SR (Gutenberg-Richter 1956) — perkiraan, anggap sensor dekat episentrum. Rumus di `server/database.py` + `web/docs.html`
- Peta pakai tile OSM (CARTO minta API key); gempa dari open data BMKG
- WA dikirim di latar (asyncio task) supaya ESP tidak timeout → event dobel
- WA_COOLDOWN masih 0

### Pending Todos

- Jeda WA (mis. 1 pesan/60 s) — ESP kirim tiap 2 s selama guncangan, grup bisa kebanjiran. Belum disetujui owner
- 3 event 2–3 g (8.0–8.4 SR) 2026-11-04 19:30:20–27 setelah reboot: guncangan sungguhan atau kabel A0 longgar? belum dijawab
- Migrasi ESP32 3 sumbu; WiFiManager/TFT untuk setel WiFi; kalibrasi COUNTS_PER_G
- Seismograf dashboard masih sintetis (belum data sensor asli); info footer "Kontrol Sistem" basi
- `tools/serial_bridge.py` belum meneruskan `peak_g`

### Blockers/Concerns

- KEAMANAN: versi lama berkas ini (commit 6d02ed8, e57f90c) memuat password WiFi lama dan login Waha di repo PUBLIK. Sudah dihapus dari versi sekarang, tapi masih ada di riwayat git → ganti password Waha + hotspot; hapus riwayat = keputusan owner (force push)
- IP Mac client bisa berubah tiap sambung ulang hotspot

## Session Continuity

Last session: 2026-11-05
Stopped at: semua fitur terverifikasi live (ESP → server → dashboard → WA terkirim), push ke GitHub, Playwright ditutup

### Next action
1. Putuskan jeda WA
2. Ganti password Waha dan hotspot (lihat Blockers)
3. Beli ESP32 → port firmware ke 3 sumbu
