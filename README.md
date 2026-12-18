# QuakeNotify — Sistem Notifikasi Gempa via WhatsApp

QuakeNotify mengirim notifikasi WhatsApp otomatis setiap kali sensor getar mendeteksi getaran. Sistem berjalan di PC Windows kamu dan mengirim WA ke nomor-nomor yang kamu daftarkan.

> Panduan lengkap dari rangkaian perangkat, firmware, kalibrasi, sampai pengaturan kirim WA ada di [`PANDUAN.md`](PANDUAN.md).

---

## Kebutuhan Sistem

Sebelum mulai, pastikan:

- **Windows 10 atau Windows 11** (64-bit)
- **Docker Desktop** — aplikasi yang menjalankan server QuakeNotify ([cara install](#1-install-docker-desktop))
- **Koneksi internet** — untuk mengunduh komponen saat pertama kali
- **Akun WhatsApp** — untuk scan QR dan mengaktifkan notifikasi

---

## Langkah Install

### 1. Install Docker Desktop

Docker Desktop adalah aplikasi yang diperlukan untuk menjalankan QuakeNotify.

1. Buka browser, pergi ke: **https://www.docker.com/products/docker-desktop/**
2. Klik tombol **"Download for Windows"**
3. Buka file installer yang sudah diunduh dan ikuti petunjuknya
4. Setelah selesai install, **restart komputer**
5. Cari **Docker Desktop** di Start Menu dan buka
6. Tunggu sampai ikon Docker di taskbar (pojok kanan bawah) berhenti berputar — artinya Docker sudah siap

> Kamu hanya perlu melakukan langkah ini sekali.

---

### 2. Unduh QuakeNotify

1. Unduh file QuakeNotify (format `.zip`) dari link yang diberikan teknisi
2. Ekstrak (klik kanan → **Extract All**) ke folder yang mudah ditemukan, misalnya `C:\QuakeNotify\`

---

### 3. Jalankan Installer

1. Masuk ke folder QuakeNotify hasil ekstrak tadi
2. Cari file **`install.ps1`**
3. Klik kanan pada file `install.ps1` → pilih **"Run with PowerShell"**
4. Jika muncul jendela konfirmasi keamanan, klik **"Yes"** atau **"Run anyway"**
5. Ikuti instruksi yang muncul di layar

> Script installer akan otomatis mengunduh komponen, menjalankan server, dan membuka dashboard di browser.

**Jika tidak bisa klik kanan "Run with PowerShell":**
1. Buka **Start Menu**, ketik `PowerShell`, klik kanan → **"Run as Administrator"**
2. Ketik perintah berikut dan tekan Enter:
   ```
   cd C:\QuakeNotify
   powershell -ExecutionPolicy Bypass -File install.ps1
   ```

---

### 4. Setup WhatsApp

Setelah dashboard terbuka di browser, kamu perlu menghubungkan akun WhatsApp:

1. Buka tab baru di browser, pergi ke: **http://localhost:3000/dashboard**
2. Login dengan:
   - Username dan password: isi di berkas env (WAHA_DASHBOARD_USERNAME dan WAHA_DASHBOARD_PASSWORD)
3. Klik tombol **"Start session"** atau **"SCAN QR"**
4. Buka WhatsApp di HP kamu
5. Ketuk **titik tiga (⋮)** di pojok kanan atas → pilih **"Perangkat Tertaut"**
6. Ketuk **"Tautkan Perangkat"** dan arahkan kamera ke QR code di layar komputer
7. Tunggu sampai status berubah menjadi **"CONNECTED"** ✓

> QR code hanya perlu di-scan sekali. Sesi akan tersimpan otomatis.

---

### 5. Tambah Penerima Notifikasi

Setelah WhatsApp terhubung, tambahkan nomor HP yang akan menerima notifikasi gempa:

1. Buka dashboard QuakeNotify: **http://localhost:8000**
2. Gulir ke bawah ke bagian **"Penerima Notifikasi"**
3. Isi form:
   - **Nama**: nama penerima (contoh: Ruang Kontrol)
   - **Nomor**: nomor WA tanpa tanda `+` dan tanpa spasi (contoh: `628123456789`)
   - **Tipe**: pilih "Personal" untuk nomor HP, "Group" untuk grup WA
4. Klik tombol **"Tambah"**
5. Ulangi untuk semua nomor yang ingin menerima notifikasi

**Format nomor yang benar:**
- ✅ `628123456789` (nomor Indonesia dengan kode negara 62)
- ❌ `+628123456789` (tanpa tanda +)
- ❌ `08123456789` (jangan pakai awalan 0)

---

### 6. Uji Coba Sistem

Untuk memastikan sistem berjalan dengan benar:

1. Di dashboard QuakeNotify, klik tombol **"Test Alert"** (jika tersedia)
2. Periksa apakah notifikasi WA diterima oleh semua penerima yang sudah didaftarkan
3. Jika notifikasi diterima → sistem siap digunakan ✓

---

## Cara Menjalankan Ulang (Setelah PC Restart)

Setiap kali PC dinyalakan ulang, jalankan kembali installer:

1. Pastikan **Docker Desktop sudah terbuka dan aktif** (ikon di taskbar tidak berputar)
2. Jalankan `install.ps1` seperti langkah 3 di atas

Atau jalankan lewat PowerShell:
```
cd C:\QuakeNotify
powershell -ExecutionPolicy Bypass -File install.ps1
```

---

## Cara Menghentikan Sistem

Untuk menghentikan QuakeNotify:

1. Buka **PowerShell** di folder QuakeNotify
2. Ketik perintah berikut dan tekan Enter:
   ```
   docker compose down
   ```

---

## Troubleshoot Masalah Umum

### Docker tidak terinstall / tidak ditemukan

**Gejala:** Muncul pesan "Docker tidak ditemukan di komputer ini"

**Solusi:**
1. Install Docker Desktop dari https://www.docker.com/products/docker-desktop/
2. Setelah install, restart komputer
3. Buka Docker Desktop dan tunggu sampai siap
4. Jalankan installer lagi

---

### Docker belum berjalan

**Gejala:** Muncul pesan "Docker belum berjalan"

**Solusi:**
1. Cari **Docker Desktop** di Start Menu dan buka
2. Tunggu sampai ikon Docker di taskbar (pojok kanan bawah) berhenti berputar
3. Jalankan installer lagi

---

### WhatsApp terputus / DISCONNECTED / tidak menerima notifikasi

**Gejala:** Status WhatsApp di dashboard menunjukkan "DISCONNECTED" atau "SCAN QR"

**Solusi:**
1. Buka **http://localhost:3000/dashboard** di browser
2. Login dengan username dan password dari berkas env
3. Klik **"SCAN QR"** dan scan ulang dengan HP WhatsApp kamu
4. Tunggu status berubah ke **"CONNECTED"**

> Ini bisa terjadi jika HP WhatsApp tidak terhubung internet dalam waktu lama, atau sesi kadaluarsa.

---

### Dashboard tidak bisa dibuka (port 8000 diblokir)

**Gejala:** Browser tidak bisa membuka `http://localhost:8000`, atau muncul "Connection refused"

**Solusi A — Cek apakah server berjalan:**
1. Buka PowerShell, ketik: `docker compose ps`
2. Pastikan status container `server` adalah **"Up"**
3. Jika status "Exit", ketik: `docker compose up -d`

**Solusi B — Firewall Windows memblokir port:**
1. Buka **Windows Defender Firewall** (cari di Start Menu)
2. Klik **"Allow an app or feature through Windows Defender Firewall"**
3. Klik **"Change settings"** → **"Allow another app..."**
4. Tambahkan Docker Desktop ke daftar yang diizinkan
5. Coba buka dashboard lagi

**Solusi C — Port 8000 dipakai aplikasi lain:**
1. Buka PowerShell, ketik: `netstat -ano | findstr :8000`
2. Jika ada aplikasi lain yang memakai port 8000, hentikan aplikasi tersebut
3. Jalankan ulang: `docker compose restart`

---

### Pesan "Permission denied" saat jalankan install.ps1

**Gejala:** PowerShell menolak menjalankan script

**Solusi:**
1. Klik kanan **PowerShell** di Start Menu → **"Run as Administrator"**
2. Ketik dan jalankan:
   ```
   Set-ExecutionPolicy -ExecutionPolicy RemoteSigned -Scope CurrentUser
   ```
3. Ketik `Y` dan Enter untuk konfirmasi
4. Coba jalankan installer lagi

---

## Informasi Teknis (untuk Teknisi)

### Struktur Sistem

```
Sensor Getar → ESP32 → Server (port 8000) → WhatsApp
                              ↓
                      Dashboard Browser
```

### Konfigurasi

| Komponen | URL / Akses |
|----------|-------------|
| Dashboard | http://localhost:8000 |
| Waha (WA Gateway) | http://localhost:3000/dashboard |
| Login Waha | isi di berkas env |

### Perintah Berguna

```bash
# Lihat status container
docker compose ps

# Lihat log server
docker compose logs -f server

# Lihat log Waha
docker compose logs -f waha

# Restart semua
docker compose restart

# Hentikan semua
docker compose down

# Jalankan ulang
docker compose up -d
```

### Flash Firmware ESP32

Firmware di-flash menggunakan PlatformIO. Ini hanya perlu dilakukan oleh teknisi saat pertama kali setup hardware:

```bash
cd firmware
# Edit src/config.h dengan SSID WiFi dan IP server yang benar
pio run --target upload
```

Lihat `firmware/src/config.h.example` untuk template konfigurasi.

---

*QuakeNotify — Sistem monitoring gempa IoT berbasis ESP32*
