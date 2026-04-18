# Roadmap: QuakeNotify — Stable & Easy Install

## Overview

Tiga fase yang menyelesaikan 9 requirement tersisa untuk menjadikan QuakeNotify stabil dan mudah diinstall di Windows oleh pengguna non-tech. Codebase sudah ~70% jalan — milestone ini bersifat hardening dan packaging, bukan greenfield. Fase 1 mengamankan firmware, Fase 2 membersihkan server dan memperbaiki dashboard, Fase 3 mengemas semuanya untuk deployer Windows non-tech.

## Phases

**Phase Numbering:**
- Integer phases (1, 2, 3): Planned milestone work
- Decimal phases (2.1, 2.2): Urgent insertions (marked with INSERTED)

- [x] **Phase 1: Firmware Hardening** - ESP32 reconnect otomatis, retry HTTP, dan konfigurasi tanpa edit source code
- [x] **Phase 2: Server Cleanup & Dashboard** - Bersihkan tech debt server, parallelkan WA send, tampilkan status WA yang real
- [x] **Phase 3: Windows Installer & Docs** - PowerShell installer satu klik dan README panduan non-tech

## Phase Details

### Phase 1: Firmware Hardening
**Goal**: ESP32 bisa pulih sendiri dari WiFi drop dan HTTP failure, dan bisa dikonfigurasi tanpa menyentuh source code
**Depends on**: Nothing (first phase)
**Requirements**: FW-01, FW-02, INST-03
**Success Criteria** (what must be TRUE):
  1. ESP32 yang kehilangan WiFi saat runtime akan reconnect sendiri dalam 30 detik tanpa perlu restart manual
  2. Jika HTTP POST alert gagal, ESP32 mencoba ulang hingga 3x dengan backoff sebelum menyerah
  3. Developer bisa mengubah WiFi SSID, password, dan server IP tanpa menyentuh `main.cpp` — cukup edit satu file konfigurasi terpisah
  4. File konfigurasi firmware tidak ter-commit ke git (ada di `.gitignore`)
**Plans**: 3 plans

Plans:
- [ ] 01-01-PLAN.md — Pisahkan config ke config.h, update .gitignore (INST-03)
- [ ] 01-02-PLAN.md — WiFi auto-reconnect dengan cooldown 30 detik (FW-01)
- [ ] 01-03-PLAN.md — HTTP retry 3x dengan exponential backoff (FW-02)

### Phase 2: Server Cleanup & Dashboard
**Goal**: Server bebas dari tech debt kritis, alert WA terkirim paralel, dan dashboard menampilkan status WA yang akurat
**Depends on**: Phase 1
**Requirements**: SRV-01, SRV-02, SRV-03, DASH-01
**Success Criteria** (what must be TRUE):
  1. Server startup tidak mengeluarkan deprecation warning dari FastAPI (lifespan context manager dipakai)
  2. Tidak ada duplicate variable di `server/main.py` — `WA_COOLDOWN` dan `last_wa_sent` hanya dideklarasikan sekali
  3. Jika ada 5 recipient WA, semua 5 pesan dikirim paralel — bukan satu per satu
  4. Dashboard menampilkan status WA session yang real (CONNECTED / DISCONNECTED / SCAN_QR) yang diambil dari Waha API, bukan hardcoded
  5. `/api/groups/join` dan `/api/groups/search` mengembalikan error terstruktur saat Waha gagal, bukan crash 500
**Plans**: 4 plans

Plans:
- [ ] 02-01-PLAN.md — Hapus duplicate variable, migrasi ke lifespan context manager (SRV-01)
- [ ] 02-02-PLAN.md — Parallelkan WA send dengan asyncio.gather, fix WebSocket concurrent mutation (SRV-02)
- [ ] 02-03-PLAN.md — Group API error handling: try/except + structured errors (SRV-03)
- [ ] 02-04-PLAN.md — Endpoint /api/waha/status + dashboard polling real-time (DASH-01)

### Phase 3: Windows Installer & Docs
**Goal**: Pengguna non-tech di Windows bisa menginstall dan menjalankan QuakeNotify dengan panduan yang jelas
**Depends on**: Phase 2
**Requirements**: INST-01, INST-02
**Success Criteria** (what must be TRUE):
  1. Pengguna Windows bisa menjalankan satu PowerShell script yang mengecek Docker, menjalankan `docker compose up`, dan membuka browser otomatis ke dashboard
  2. README menjelaskan seluruh proses install (Docker, scan QR WA, tambah recipient) dalam langkah-langkah bernomor yang bisa diikuti tanpa pengetahuan teknis
  3. README mencakup troubleshoot untuk masalah umum: Docker tidak terinstall, WA disconnect, port 8000 diblokir firewall
**Plans**: 2 plans

Plans:
- [x] 03-01-PLAN.md — PowerShell installer + fix docker-compose image Windows (INST-01)
- [x] 03-02-PLAN.md — README panduan install non-tech Windows (INST-02)

## Progress

**Execution Order:**
Phases execute in numeric order: 1 → 2 → 3

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 1. Firmware Hardening | 3/3 | Complete | 2026-04-18 |
| 2. Server Cleanup & Dashboard | 4/4 | Complete | 2026-04-18 |
| 3. Windows Installer & Docs | 2/2 | Complete | 2026-04-18 |
