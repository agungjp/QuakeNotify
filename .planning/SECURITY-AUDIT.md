# Audit keamanan repo publik (18 Des 2026)

Pemeriksaan terfokus, baca-saja, atas berkas ter-track dan 43 commit.

## Sudah dikerjakan (commit 9b108b6, f7508fd)
- Kunci API dan login WAHA dipindah ke berkas env (tidak ikut git); kunci lama diganti dan ditolak (401).
- Port WAHA hanya di 127.0.0.1; default kunci di server dikosongkan.
- Nomor WA, sandi WiFi lama dan tangkapan layar dihapus dari HEAD.
- Installer membuat kunci acak; PANDUAN.md punya bagian Keamanan.

## Bersih
Tidak ada kunci cloud/token/private key di riwayat; tidak ada berkas rahasia ter-track; tidak ada sink XSS; SQL berparameter.

## Temuan terbuka
| # | Temuan | Keparahan | Usulan perbaikan |
|---|---|---|---|
| 1 | CORS `*` di server: situs mana pun di browser bisa memanggil API lokal (hapus penerima, ubah pengaturan, kirim WA lewat /api/test) | Sedang | Hapus CORSMiddleware (dashboard satu asal dengan server) |
| 2 | Semua endpoint tanpa autentikasi; orang di LAN yang sama bisa kirim /api/alert palsu | Sedang di LAN, tinggi bila dibuka ke internet | Token rahasia di header untuk ESP32 dan dashboard (perlu flash ulang firmware); wajib bila server dibuka ke internet |
| 3 | Panjang `unit`, `name`, `chat_id` tidak dibatasi (nama 3000 karakter diterima) | Rendah | Batasi `max_length` di model Pydantic |
| 4 | Kontainer server berjalan sebagai root | Rendah | Tambah USER non-root di Dockerfile |
| 5 | Sisa data pribadi di `.planning/STATE.md` (IP LAN, user SSH perangkat teman); riwayat lama masih memuat nomor WA dan kredensial lama | Rendah | Bersihkan STATE.md; riwayat hanya lewat tulis ulang + force push (belum dipilih) |
| 6 | Versi dependensi (fastapi, uvicorn, httpx) belum dicek ke database kerentanan | BELUM VERIFIED | Cek OSV (mengirim nama paket keluar, perlu izin) |

## Catatan
- Untuk jaringan rumah, #1 menutup risiko terbesar.
- Bila kredensial lama di riwayat (WiFi, login hotspot) masih aktif, ganti.
