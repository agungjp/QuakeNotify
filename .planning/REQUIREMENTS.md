# Requirements — QuakeNotify v1 Stable

**Milestone:** Stable & Easy Install
**Generated:** 2026-04-18
**Status:** Active

---

## v1 Requirements

### Firmware Stability

- [ ] **FW-01**: ESP32 auto-reconnect WiFi jika koneksi putus saat runtime tanpa reset manual
- [ ] **FW-02**: ESP32 retry kirim HTTP POST alert jika gagal, maksimal 3x dengan exponential backoff

### Server Stability

- [ ] **SRV-01**: Hapus duplicate variable `last_wa_sent`/`WA_COOLDOWN` dan ganti `@app.on_event("startup")` ke lifespan context manager
- [ ] **SRV-02**: WA send ke multiple recipients dijalankan paralel dengan `asyncio.gather`, bukan sequential for-loop
- [ ] **SRV-03**: `/api/groups/join` dan `/api/groups/search` punya proper error handling — check status code, try/except, return structured error

### Dashboard

- [ ] **DASH-01**: Status WA session menampilkan state real dari Waha API (poll `/api/waha/status` endpoint baru), bukan hardcoded "WORKING"

### Windows Installer & Dokumentasi

- [ ] **INST-01**: PowerShell installer script untuk Windows — cek Docker, jalankan `docker compose up`, buka browser otomatis
- [ ] **INST-02**: README panduan install Windows untuk non-tech dengan langkah jelas dan troubleshoot umum
- [ ] **INST-03**: Mekanisme konfigurasi firmware (WiFi SSID, password, server IP) tanpa edit source code langsung — via config file atau captive portal

---

## v2 Requirements (Deferred)

- Autentikasi dashboard (Basic Auth / bearer token)
- OTA firmware update
- Real ADC streaming untuk seismograph yang akurat
- Persistent alert buffer di ESP32 jika server down
- Multi-sensor support (lebih dari 1 ESP32)

---

## Out of Scope

- Cloud deployment — sistem ini untuk LAN/lokal
- Mobile app — dashboard web sudah cukup
- HTTPS/TLS — overhead tidak perlu untuk LAN use case

---

## Traceability

| REQ-ID | Phase | Status |
|--------|-------|--------|
| FW-01 | Phase 1 | Pending |
| FW-02 | Phase 1 | Pending |
| INST-03 | Phase 1 | Pending |
| SRV-01 | Phase 2 | Pending |
| SRV-02 | Phase 2 | Pending |
| SRV-03 | Phase 2 | Pending |
| DASH-01 | Phase 2 | Pending |
| INST-01 | Phase 3 | Pending |
| INST-02 | Phase 3 | Pending |
