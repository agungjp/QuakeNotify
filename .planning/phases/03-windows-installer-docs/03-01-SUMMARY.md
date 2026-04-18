---
plan: 03-01
phase: 03-windows-installer-docs
status: complete
completed: 2026-04-18
requirements:
  - INST-01
---

# Summary: PowerShell Installer + Docker Compose Fix (INST-01)

## What Was Built

`install.ps1` — PowerShell installer one-click untuk Windows, dan `docker-compose.yml` diupdate agar Waha image kompatibel Windows x86_64.

## Changes Made

| File | Change |
|------|--------|
| `docker-compose.yml` | Ganti image Waha dari `devlikeapro/waha:noweb-arm` ke `devlikeapro/waha:noweb`; tambah komentar platform |
| `install.ps1` | Buat baru — 148 baris PowerShell installer dengan 4 langkah: cek Docker, cek Docker running, docker compose up -d, poll localhost:8000 + buka browser |

## Installer Flow

1. Cek `docker --version` → exit dengan link docker.com jika tidak ada
2. Cek `docker ps` → exit dengan instruksi buka Docker Desktop jika daemon tidak aktif
3. `docker compose up -d` → exit dengan troubleshoot jika gagal
4. Poll `http://localhost:8000` max 30 detik → `Start-Process` buka browser jika ready
5. Tampilkan langkah selanjutnya (setup WA QR)

## Verification Results

- `docker-compose.yml` berisi `devlikeapro/waha:noweb` ✓
- `install.ps1` ada di root project (148 baris) ✓
- Script berisi `docker compose up` ✓
- Script berisi `localhost:8000` polling + `Start-Process` ✓
