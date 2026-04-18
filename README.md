# QuakeNotify

Sistem monitoring gempa sederhana berbasis IoT yang mendeteksi getaran dan mengirim notifikasi WhatsApp secara otomatis.

## Cara Kerja

```
[Sensor Getar] → [Buzzer Bunyi] → [ESP32 baca pin]
                                        ↓ (WiFi HTTP)
                                  [Server Laptop]
                                        ↓
                              [Web Dashboard] + [WhatsApp API]
                                                      ↓
                                              [Penerima WA]
```

1. Gempa terjadi → sensor getar aktif → buzzer berbunyi
2. ESP32 membaca pin buzzer (HIGH) via GPIO
3. ESP32 kirim HTTP POST ke server laptop via WiFi
4. Server simpan event dan kirim notifikasi WhatsApp ke daftar penerima
5. Dashboard web menampilkan riwayat dan status

## Hardware

| Komponen | Fungsi |
|----------|--------|
| ESP32 | Mikrokontroler utama + WiFi |
| Sensor getar (spring/kontak) | Deteksi getaran gempa |
| Buzzer | Alarm lokal |
| 4x Baterai AA | Power supply |
| PCB Prototype | Mounting komponen |

### Wiring ESP32

| Pin ESP32 | Ke |
|-----------|----|
| GPIO 4 | Output buzzer (baca status) |
| 3V3 | VCC sensor |
| GND | GND |

## Software Stack

| Layer | Teknologi |
|-------|-----------|
| Backend | FastAPI (Python) |
| Frontend | HTML + Alpine.js + Tailwind CDN |
| Database | SQLite |
| WhatsApp | Fonnte API |
| Container | Docker Compose |

## Struktur Project

```
QuakeNotify/
├── firmware/
│   └── esp32/
│       └── main.ino          # Kode Arduino ESP32
├── server/
│   ├── main.py               # FastAPI app
│   ├── database.py           # SQLite models
│   ├── requirements.txt
│   └── Dockerfile
├── web/
│   └── index.html            # Dashboard + settings
├── docker-compose.yml
└── README.md
```

## Setup Server

### Prasyarat
- Docker + Docker Compose
- Akun Fonnte (fonnte.com) untuk WhatsApp API

### Jalankan

```bash
# Clone repo
git clone <repo-url>
cd QuakeNotify

# Konfigurasi environment
cp .env.example .env
# Edit .env: isi FONNTE_TOKEN dan SERVER_IP

# Jalankan
docker compose up -d
```

Dashboard tersedia di: `http://localhost:8080`

### Environment Variables

```env
FONNTE_TOKEN=your_fonnte_token
SERVER_IP=192.168.x.x        # IP laptop di jaringan lokal
SERVER_PORT=8080
```

## Setup ESP32

1. Install Arduino IDE + board ESP32
2. Buka `firmware/esp32/main.ino`
3. Isi konfigurasi WiFi dan server:

```cpp
const char* ssid     = "NAMA_WIFI";
const char* password = "PASSWORD_WIFI";
const char* serverUrl = "http://192.168.x.x:8080/api/alert";
```

4. Upload ke ESP32

## Fitur Dashboard

- **Live status** — apakah sistem aktif/online
- **Riwayat gempa** — list event dengan timestamp
- **Manajemen penerima WA** — tambah/hapus nomor HP
- **Test notifikasi** — kirim WA manual untuk cek koneksi

## API Endpoint

```
POST /api/alert          # Dari ESP32 saat deteksi
GET  /api/events         # Riwayat event
GET  /api/recipients     # Daftar penerima WA
POST /api/recipients     # Tambah penerima
DELETE /api/recipients/{id}  # Hapus penerima
```

## Pesan WhatsApp

```
🚨 *PERINGATAN GEMPA*

Terdeteksi getaran pada:
📅 18 April 2026, 14:32:05 WIB
📍 Sensor: QuakeNotify Unit-1

Harap waspada dan ikuti prosedur keselamatan.
```

## Lisensi

MIT
