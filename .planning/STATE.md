---
gsd_state_version: 1.0
milestone: v1.0
milestone_name: milestone
status: complete
stopped_at: All phases complete — milestone v1.0 done
last_updated: "2026-04-19"
last_activity: 2026-04-19 -- Deploy ke Mac client berhasil, ESP8266 di-flash, WA aktif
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
**Current focus:** Production deploy — Mac client (user: nw, IP hotspot: 172.20.10.2)

## Current Position

Phase: DEPLOYED (post-milestone)
Status: Running di Mac client via Docker
Last activity: 2026-04-19 -- Deploy selesai, ESP8266 flashed, WA group aktif

Progress: [██████████] 100%

## Deployment State

**Mac client:**
- Host: `nw@172.20.10.2` (hotspot iPhone "iPhone")
- SSH: `ssh quake-client` (key sudah di authorized_keys)
- Repo: `~/QuakeNotify` (download via ZIP dari GitHub)
- Docker: server port 8000, waha port 3000
- Waha login: `admin` / `admin123`
- Waha session: WORKING (nomor 6285353235783 — Nungky Widiasri)
- WA recipient: group `Quake Notify` (120363427041574534@g.us)

**ESP8266:**
- Port: `/dev/cu.usbserial-10`
- WiFi: `iPhone` / `bolekkakak`
- SERVER_URL: `http://172.20.10.2:8000/api/alert`
- Status: flashed 2026-04-19

**Perubahan dari sesi ini:**
- `server/main.py`: WA_COOLDOWN diubah dari 30 → 0
- `firmware/src/config.h`: WiFi + SERVER_URL diupdate ke hotspot iPhone
- `docker-compose.yml` di client: Waha image ganti ke noweb-arm, auth admin/admin123

## Accumulated Context

### Decisions

- Deploy target: Mac client (bukan Windows) — user punya Mac, lebih simpel
- Remote access: SSH via jaringan lokal (IP `172.20.10.2`)
- Waha auth: admin/admin123 (password plain, versi baru Waha generate hash otomatis)
- WA_COOLDOWN: 0 — tidak ada delay antar notifikasi
- Init: INST-03 grouped dengan firmware (bukan installer) karena semua menyentuh `main.cpp` / firmware build
- Init: DASH-01 grouped dengan SRV-* karena butuh endpoint server baru `/api/waha/status`
- Init: 3 phases dipilih (bukan 5-8) karena 9 req brownfield — padding phases akan artificial

### Pending Todos

- Verifikasi end-to-end: ESP getarkan sensor → WA masuk ke group
- Test reconnect WiFi ESP8266 jika hotspot restart

### Blockers/Concerns

- IP Mac client bisa berubah jika ada device lain rebut 172.20.10.2 di hotspot
- SSH key di Mac client bersifat sementara (untuk sesi ini) — perlu keputusan apakah dijaga atau dihapus

## Session Continuity

Last session: 2026-04-19
Stopped at: ESP8266 di-flash dengan config hotspot iPhone, menunggu test end-to-end
Resume file: None
