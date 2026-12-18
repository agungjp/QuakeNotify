# Panduan QuakeNotify: dari kotak sampai jalan

Untuk teman yang menerima proyek ini. Untuk cara install server di Windows lewat `install.ps1`, lihat juga `README.md`. Panduan ini melengkapi dengan perangkat keras, firmware, kalibrasi, dan pengaturan.

## 1. Gambaran

```
Sensor ADXL335 ──► ESP32 ──WiFi──► Server di laptop (Docker, port 8000) ──► WhatsApp (WAHA)
                      │                       │
                 buzzer + LED            Dashboard di browser (http://localhost:8000)
```

- ESP32 membaca getaran, menghitung seberapa jauh X/Y/Z bergeser dari kondisi diam, dan mengirim alarm ke server lewat WiFi.
- Server menyimpan event, menampilkannya di dashboard, dan mengirim WhatsApp ke penerima.
- Server dan ESP32 harus berada di **jaringan WiFi yang sama**. ESP32 hanya bisa WiFi **2,4 GHz**.

## 2. Bahan

| Bahan | Catatan |
|---|---|
| ESP32 DevKit (kabel USB data) | Kabel yang hanya untuk mengisi daya tidak akan terbaca |
| Sensor ADXL335 (3 sumbu, analog) | |
| Buzzer pasif atau piezo 5 V | Buzzer aktif tidak cocok |
| Transistor NPN BC547 | Dengan resistor 1 kΩ dan 10 kΩ |
| Dioda 1N5819 atau 1N4148 | Hanya untuk buzzer magnetik (berkumparan) |
| LED 5 mm dan resistor 220 sampai 330 Ω | Berkedip saat gempa |
| Kapasitor 470 µF dan 100 nF (disarankan) | Meredam lonjakan daya WiFi |
| Laptop Windows 10/11 dengan Docker Desktop | |
| HP dengan WhatsApp | Untuk scan QR satu kali |

## 3. Rangkai

Gambar lengkap dan tabel pin ada di `firmware/WIRING.md`. Ringkasnya:

| Bagian | Sambungan |
|---|---|
| Sensor VCC dan GND | 3V3 dan GND ESP32 |
| Sensor X, Y, Z | GPIO34, GPIO35, GPIO32 |
| Buzzer (+) | VIN (5 V) |
| Buzzer (−) | Kolektor BC547 |
| Emitor BC547 | GND |
| GPIO25 | Resistor 1 kΩ ke basis BC547, dan resistor 10 kΩ dari basis ke GND |
| LED | GPIO27 lewat resistor 220 sampai 330 Ω, kaki pendek ke GND |

Kaki BC547 (sisi datar menghadap kamu): C, B, E dari kiri ke kanan. Cek datasheet bila ragu. Semua GND disatukan.

Layar tidak dipakai di versi ini.

## 4. Jalankan server di laptop

1. Install Docker Desktop, buka, tunggu sampai siap.
2. Ambil proyeknya (`git clone` atau unduh zip) ke folder, misalnya `C:\QuakeNotify`.
3. Siapkan berkas rahasia. Salin contohnya (`.env.example`) jadi berkas bernama `.env` di folder yang sama, lalu isi tiga baris kosongnya dengan nilai acak buatanmu sendiri (`WAHA_API_KEY`, `WAHA_DASHBOARD_USERNAME`, `WAHA_DASHBOARD_PASSWORD`). Berkas ini tidak ikut git dan jangan dikirim ke siapa pun. Kalau memakai `install.ps1`, langkah ini otomatis.
4. Di folder itu, jalankan `install.ps1` (klik kanan, Run with PowerShell), atau:
   ```
   docker compose up -d --build
   ```
5. Buka dashboard: **http://localhost:8000**

Image WAHA di `docker-compose.yml` sudah untuk Windows (`noweb`). Di Mac Apple Silicon ganti ke `noweb-arm`.

## 5. Hubungkan WhatsApp

1. Buka WAHA: **http://localhost:3000/dashboard**. Login dan kata sandinya kamu isi sendiri di berkas env (salin dari contohnya, isi WAHA_API_KEY, WAHA_DASHBOARD_USERNAME, WAHA_DASHBOARD_PASSWORD dengan nilai acak, lalu docker compose up -d).
2. Mulai sesi `default`, lalu scan QR: WhatsApp di HP, lalu Perangkat tertaut, lalu Tautkan perangkat.
3. Tunggu status **WORKING**. Di dashboard, kartu Kontrol sistem menampilkan status yang sama.
4. Kalau muncul `Connection Failure` atau sesi gagal: logout sesi itu di WAHA, mulai lagi, dan scan QR baru.

Data login WhatsApp tersimpan di folder `waha-data/` (tidak ikut git). Tiap laptop scan QR sendiri.

## 6. Tambah penerima dan atur kapan WA dikirim

Di dashboard, tab **Penerima**:
- Tambah nomor (format `628123456789`, tanpa `+` dan tanpa awalan 0) atau grup.
- Tekan **Test kirim WA** di kartu Kontrol sistem untuk memastikan pesan sampai.

Di bagian **Kapan WA dikirim** pada tab yang sama, pilih satu:

| Pilihan | Artinya |
|---|---|
| Setiap kejadian | Setiap deteksi langsung dikirim. Paling ramai |
| Selisih SR | Kejadian baru langsung dikirim, lalu hanya bila SR berubah sebesar angka yang diisi dari kiriman terakhir |
| Interval waktu | Paling cepat sekali tiap N detik selama gempa |

Kejadian dianggap baru bila sudah lewat 60 detik sejak event terakhir. Event tetap selalu tersimpan di riwayat, hanya WA yang diatur.

## 7. Flash firmware ESP32

1. Install **PlatformIO** (ekstensi di VS Code, atau `pip install platformio`).
2. Windows mungkin perlu driver **CH340** agar ESP32 terbaca sebagai port COM.
3. Salin `firmware/src/config.h.example` menjadi `firmware/src/config.h`, lalu isi:
   - `WIFI_SSID`: nama WiFi **2,4 GHz**.
   - `WIFI_PASSWORD`: kata sandinya.
   - `SERVER_URL`: `http://<IP laptop>:8000/api/alert`. IP laptop dilihat dengan `ipconfig` (alamat IPv4 WiFi).
   `config.h` tidak ikut git, jadi aman. Jangan membagikannya.
4. Izinkan port 8000 di firewall Windows (PowerShell sebagai Administrator):
   ```
   netsh advfirewall firewall add rule name="QuakeNotify" dir=in action=allow protocol=TCP localport=8000
   ```
5. Flash: `cd firmware`, lalu `pio run --target upload`.
6. Lihat log: `pio device monitor`. Yang diharapkan: `WiFi connected - IP: ...`.

**IP laptop bisa berubah** (DHCP). Kalau berubah, ESP32 berhenti mengirim. Solusi tetap: reservasi IP laptop di router, atau ubah `SERVER_URL` lalu flash ulang.

## 8. Cek berjalan

- Di dashboard, kartu sensor menampilkan **Nilai sensor** dengan status **langsung**, dan seismograf di dasar peta bergerak.
- Saat sensor diam, **Delta** harusnya kecil (di bawah sekitar 15). Ambang alarm bawaan 60.

## 9. Kalibrasi

Letakkan sensor di tempat dan posisi akhir, **diam**. Di serial monitor, ketik:

| Perintah | Fungsi |
|---|---|
| `c` | Kalibrasi ulang baseline (sensor harus diam) |
| `+` atau `-` | Naikkan atau turunkan ambang 2 hitungan (hilang saat reset) |
| `b` | Tes buzzer dan LED tanpa mengirim WA |
| `t` | Tes pulsa gempa: mengirim alarm sungguhan, termasuk WA |
| `s` | Tes kirim ke server |
| `m` | Bisukan buzzer |
| `r` | Reset hitungan |

Untuk nilai g yang lebih akurat, miringkan sensor 90 derajat sehingga satu sumbu menghadap ke bawah. Selisih nilai mentah itu adalah hitungan per 1 g. Angka itu menggantikan `COUNTS_PER_G` di `firmware/src/main.cpp` dan di `web/index.html`.

## 10. Lokasi sensor di peta

Di kartu sensor, tekan ikon pin, lalu klik titik sensor di peta. Lokasi tersimpan di server.

## 11. Masalah umum

| Gejala | Penyebab dan solusi |
|---|---|
| Sensor diam tapi alarm bunyi | Periksa delta saat diam. Firmware sudah mematikan mode hemat daya WiFi karena itu menggeser pembacaan. Pasang kapasitor 470 µF di VIN dan 100 nF di tiap output sensor. Kalibrasi ulang dengan `c` |
| ESP32 tidak nyambung WiFi | Log menampilkan daftar WiFi yang terlihat ESP. Pastikan nama WiFi 2,4 GHz ada di daftar dan kata sandinya benar |
| Dashboard "menunggu data sensor" | ESP32 mati, tidak satu WiFi, IP di `SERVER_URL` salah, atau firewall memblokir port 8000 |
| Port ESP32 tidak muncul | Ganti kabel (harus kabel data), colok ulang, pasang driver CH340 |
| WA tidak terkirim | Cek status WAHA harus WORKING. Kalau gagal, ulangi bagian 5 |
| Buzzer tidak bunyi | Cek kaki BC547 (C, B, E), arah kaki buzzer, dan tes dengan `b`. Buzzer pasif, bukan aktif |

## 12. Catatan

- Skala SR dan MMI di pesan WA adalah **perkiraan kasar**. Satu sensor tidak tahu jarak ke pusat gempa.
- Jangan pasang daya BMS dan kabel USB bersamaan saat flash.
- Folder `data/` (riwayat) dan `waha-data/` (sesi WhatsApp) tidak ikut git.

## 13. Keamanan

Repo ini publik, jadi:

- Jangan menaruh sandi WiFi, kunci, atau nomor WA di berkas yang ikut git. WiFi ada di `firmware/src/config.h` dan rahasia WAHA di berkas rahasia tadi; keduanya sudah diabaikan git.
- Server dan dashboard (port 8000) tidak punya login. Pakai hanya di jaringan rumah atau kantor. Jangan buka portnya ke internet (port forward, tunnel publik) tanpa menambah autentikasi dulu.
- Port WAHA (3000) hanya bisa dibuka dari laptop itu sendiri.
- Kalau kunci atau sandi pernah tertulis di repo atau terkirim ke orang lain, ganti nilainya di berkas rahasia, lalu `docker compose up -d --force-recreate`.
