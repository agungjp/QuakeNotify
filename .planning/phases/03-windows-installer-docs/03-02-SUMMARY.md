---
plan: 03-02
phase: 03-windows-installer-docs
status: complete
completed: 2026-04-18
requirements:
  - INST-02
---

# Summary: README Panduan Install Non-Tech Windows (INST-02)

## What Was Built

`README.md` lengkap berbahasa Indonesia — menggantikan README lama yang masih merujuk Fonnte API dan tidak mencakup instalasi Windows.

## Changes Made

| File | Change |
|------|--------|
| `README.md` | Tulis ulang lengkap — 268 baris, panduan install Windows non-tech + troubleshoot |

## Content Sections

1. **Kebutuhan Sistem** — Windows 10/11, Docker Desktop, koneksi internet, WhatsApp
2. **Langkah Install** (6 langkah bernomor):
   - Install Docker Desktop
   - Unduh QuakeNotify
   - Jalankan `install.ps1`
   - Setup WhatsApp (scan QR step-by-step)
   - Tambah penerima notifikasi (format nomor yang benar)
   - Uji coba sistem
3. **Cara Menjalankan Ulang** setelah PC restart
4. **Cara Menghentikan** sistem
5. **Troubleshoot** (5 kasus):
   - Docker tidak terinstall
   - Docker belum berjalan
   - WhatsApp terputus / DISCONNECTED
   - Port 8000 diblokir (3 solusi alternatif)
   - Permission denied saat jalankan install.ps1
6. **Informasi Teknis** untuk teknisi (struktur sistem, konfigurasi, perintah berguna, flash firmware)

## Verification Results

- README.md ada (268 baris, > 100 minimum) ✓
- Referensi `install.ps1` ada (6 kali) ✓
- `localhost:3000` ada (3 kali) ✓
- Section Troubleshoot ada ✓
- DISCONNECTED/terputus ada ✓
- port 8000 diblokir ada ✓
