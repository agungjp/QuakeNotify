# Rangkaian QuakeNotify ESP32 (revisi 2026-12-18)

Fungsi: sensor ADXL335 (X/Y/Z) mendeteksi gerakan, buzzer berbunyi, layar ST7789 menampilkan status, alert dikirim ke server lewat WiFi.

## Daya
```
Modul baterai 5V 2A (BMS + boost) ──► +5V rail ──► pin VIN (5V) ESP32 devkit
                                   └─► kolektor/sisi + buzzer
GND modul ───────────────────────────► GND bersama (ESP32, sensor, layar, buzzer, LED)
```
- Pasang **kapasitor elektrolit 470 µF 10V+** antara +5V dan GND, sedekat mungkin dengan pin VIN (WiFi menarik lonjakan ±300–500 mA; tanpa ini ESP32 bisa brownout/reset).
- Pasang **100 nF keramik** di +5V dan di 3V3 terhadap GND.
- Regulator 3,3V on-board devkit (AMS1117) yang mensuplai sensor + layar. Total beban 3,3V < 150 mA, aman.
- Saat USB dicolok untuk flash, lepas kabel baterai ke VIN (jangan dua sumber 5V sekaligus tanpa dioda).

## Pin
| Bagian | Pin modul | Pin ESP32 | Catatan |
|---|---|---|---|
| ADXL335 | VCC | 3V3 | **bukan 5V** (output analog diskala ke 3,3V) |
| | GND | GND | |
| | X / Y / Z | GPIO34 / GPIO35 / GPIO32 | ADC1 saja (ADC2 bentrok dengan WiFi). Tambah 100 nF dari tiap output ke GND bila modul belum punya |
| ST7789 1.3" 240x240 | VCC | 3V3 | |
| | GND | GND | |
| | SCL (clock) | GPIO18 | SPI SCK |
| | SDA (data) | GPIO23 | SPI MOSI |
| | RES | GPIO4 | |
| | DC | GPIO16 | |
| | BLK (backlight) | 3V3 | tanpa pin CS di kebanyakan modul 1.3" |
| Tombol bisu | satu kaki | GPIO0 | kaki lain ke GND (tombol BOOT onboard juga bisa) |
| LED eksternal | anode via 330 Ω | GPIO27 | katoda ke GND |
| Buzzer | lihat bawah | GPIO25 | |

## Buzzer (driver transistor)
GPIO ESP32 hanya sanggup ±12 mA; buzzer dari 5V lewat transistor supaya nyaring.
```
GPIO25 ──[1 kΩ]── B (NPN 2N2222 / BC337)
                  E ── GND
5V ── (+) buzzer (−) ── C
Dioda 1N4148 paralel buzzer (katoda ke +5V, anoda ke kolektor)  ← wajib bila buzzer magnetik/coil
Resistor 10 kΩ dari B ke GND (pull-down, buzzer tidak bunyi saat boot)
```
Buzzer pasif/piezo 5V dipakai karena firmware membangkitkan nada 2700 Hz lewat `tone()`. Buzzer aktif (nada sendiri) tidak cocok.

## Peringatan
- GPIO0 dan GPIO2 pin strapping: jangan tahan LOW saat boot kecuali ingin masuk mode flash.
- GPIO34/35 hanya input, itu sebabnya dipakai untuk sensor.
- ADC ESP32 tidak linear di ujung rentang; kalibrasi `COUNTS_PER_G` dengan memiringkan sensor 90° (selisih raw = counts per g).

## Rangkaian lengkap saat ini (tanpa layar; layar ditunda)
Transistor buzzer BC547 (kaki TO-92, sisi datar ke depan: C B E), dioda pelindung 1N5819 (garis/katoda ke 5V), hanya untuk buzzer magnetik.

```
 BMS 5V ──┬──────────────────────────► VIN (5V) ESP32 ──┬── (+) buzzer
          │  [470 µF]  [100 nF]                          │     dioda 1N5819 paralel buzzer
 BMS GND ─┴──────────────────────────► GND bersama       │     (katoda ke 5V, anoda ke kolektor)
                                                         │
 ESP32 3V3 ──► VCC ADXL335                  (−) buzzer ──┴── C  BC547
 ESP32 GND ──► GND ADXL335                  GPIO25 ─[1 kΩ]── B
 GPIO34 ◄── X  ADXL335  (+ 100 nF ke GND)                │   ─[10 kΩ]── GND
 GPIO35 ◄── Y  ADXL335  (+ 100 nF ke GND)                E ── GND
 GPIO32 ◄── Z  ADXL335  (+ 100 nF ke GND)
 GPIO27 ─[330 Ω]─ LED ─ GND      GPIO0 ─ tombol bisu ─ GND (tombol BOOT onboard juga bisa)
```
Jangan pasang BMS 5V dan kabel USB bersamaan saat flash.
