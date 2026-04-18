# QuakeNotify

## What This Is

QuakeNotify adalah sistem monitoring gempa IoT berbasis ESP32 yang mengirim notifikasi WhatsApp secara otomatis saat sensor getar aktif. Server berjalan di PC via Docker, firmware di-flash ke ESP32, dan dashboard web diakses lewat browser. Tujuan milestone ini: sistem stabil dipakai dan mudah diinstall oleh orang non-tech di Windows.

## Core Value

Alert WhatsApp terkirim setiap kali sensor getar aktif — tanpa putus, tanpa perlu intervensi manual.

## Requirements

### Validated

- ✓ ESP32 baca sensor getar via ADC, kirim HTTP POST ke server — existing
- ✓ Server FastAPI terima alert, simpan ke SQLite, broadcast WebSocket ke dashboard — existing
- ✓ Dashboard HTML live monitoring dengan Alpine.js + seismograph canvas — existing
- ✓ WA notifikasi via Waha container ke personal dan group — existing
- ✓ Manajemen recipients (add/delete) dari dashboard — existing

### Active

- [ ] ESP32 auto-reconnect WiFi jika koneksi putus saat runtime
- [ ] Dashboard tampilkan status WA yang real (bukan hardcoded "WORKING")
- [ ] Installer script Windows: satu klik setup Docker + server + scan QR
- [ ] Firmware dikonfigurasi tanpa edit source code (WiFi config via portal atau file)
- [ ] README panduan lengkap: install, setup WA, flash firmware, troubleshoot

### Out of Scope

- Autentikasi user di dashboard — terlalu kompleks untuk target user non-tech di LAN
- OTA firmware update — butuh infrastruktur terpisah, bukan prioritas v1
- Real ADC streaming ke seismograph — ESP32 hanya kirim event, bukan stream data
- Cloud deployment — sistem ini untuk LAN/lokal

## Context

- Codebase sudah ~70% jalan: server, firmware, dashboard, WA semua berfungsi
- Target deployer: orang non-tech di Windows — bukan developer
- Firmware upload tetap butuh USB + PC dengan PlatformIO, tapi bisa dilakukan sekali
- Waha ARM64 image — perlu cek kompatibilitas Docker Desktop Windows (x86_64 emulation)
- Known issues dari codebase audit: duplicate `last_wa_sent` var, deprecated `@app.on_event`, sequential WA send, WiFi no-reconnect

## Constraints

- **Platform**: Windows target untuk server — Docker Desktop + WSL2
- **User skill**: Non-tech — installer harus minimal terminal, maksimal double-click
- **Hardware**: ESP32 dev board + sensor getar mekanik (buzzer output ~0.7V via voltage divider)
- **WA Gateway**: Waha `noweb-arm` image — perlu emulasi ARM di Windows Docker
- **Firmware**: PlatformIO untuk compile+upload — masih butuh developer untuk flash pertama kali

## Key Decisions

| Decision | Rationale | Outcome |
|----------|-----------|---------|
| Windows installer pakai PowerShell/batch script | Target user non-tech di Windows, Docker CLI tersedia | — Pending |
| Firmware config via hardcoded constants | Captive portal terlalu kompleks; flash sekali oleh developer | — Pending |
| Tidak tambah auth di server | LAN-only deployment, auth menambah friction bagi non-tech | — Pending |
| Fix WiFi reconnect di firmware | Critical path — tanpa ini alert bisa berhenti tanpa diketahui | — Pending |

## Evolution

This document evolves at phase transitions and milestone boundaries.

**After each phase transition** (via `/gsd-transition`):
1. Requirements invalidated? → Move to Out of Scope with reason
2. Requirements validated? → Move to Validated with phase reference
3. New requirements emerged? → Add to Active
4. Decisions to log? → Add to Key Decisions
5. "What This Is" still accurate? → Update if drifted

**After each milestone** (via `/gsd-complete-milestone`):
1. Full review of all sections
2. Core Value check — still the right priority?
3. Audit Out of Scope — reasons still valid?
4. Update Context with current state

---
*Last updated: 2026-04-18 after initialization*
