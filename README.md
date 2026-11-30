# Mesin Nomor Antrian — ESP32 + 3 Tombol + LCD I2C + Buzzer

Antrean di loket tidak perlu lagi berdesakan. Pengunjung menekan tombol
AMBIL NOMOR, nomor antrean bertambah dan tampil di LCD. Petugas menekan
tombol PANGGIL untuk memanggil nomor berikutnya — buzzer berbunyi dua
kali dan LCD menampilkan nomor yang dipanggil beserta pesan "SILAKAN
MASUK". Tombol RESET (ditahan 2 detik) mengembalikan nomor ke 0.
Nomor terakhir tersimpan di Preferences (flash ESP32), jadi tidak hilang
walau listrik mati.

Video penjelasan (60 detik):
https://youtube.com/shorts/GFUyXBQKRPQ

## Komponen

| Bagian | Keterangan |
|---|---|
| ESP32 DevKit | Otak alat |
| LCD 16x2 I2C (0x27) | Tampil nomor antrean + nomor yang dipanggil |
| Tombol AMBIL NOMOR | Tambah nomor (GPIO13, aktif LOW) |
| Tombol PANGGIL | Panggil nomor berikutnya (GPIO12, aktif LOW) |
| Tombol RESET | Reset ke 0, tahan 2 detik (GPIO14, aktif LOW) |
| Buzzer aktif HIGH | Bunyi saat nomor diambil / dipanggil / reset (GPIO25) |
| Adaptor 5V USB 2A | Catu daya |

## Wiring

| Dari | Ke |
|---|---|
| LCD SDA | ESP32 GPIO21 |
| LCD SCL | ESP32 GPIO22 |
| LCD VCC | 5V adaptor |
| Tombol AMBIL NOMOR | ESP32 GPIO13 → GND |
| Tombol PANGGIL | ESP32 GPIO12 → GND |
| Tombol RESET | ESP32 GPIO14 → GND |
| Buzzer + | ESP32 GPIO25 |
| Buzzer - | GND |
| Adaptor 5V | ESP32 VIN 5V |
| Semua GND | Digabung |

Skema lengkap: [schematic.png](schematic.png)

## Cara kerja

1. Pengunjung tekan AMBIL NOMOR → nomor bertambah 1 (maks 999, lalu
   berputar ke 1), tampil di LCD, buzzer bunyi 1 kali.
2. Petugas tekan PANGGIL → nomor yang dipanggil naik 1, LCD tampil
   "NOMOR ... / SILAKAN MASUK" selama 2 detik, buzzer bunyi 2 kali.
   Kalau semua nomor sudah dipanggil, tombol PANGGIL tidak bereaksi.
3. Tombol RESET ditahan 2 detik → nomor kembali ke 0, buzzer bunyi
   3 kali. Tahan 2 detik sengaja dibuat supaya reset tidak terjadi
   karena tombol tidak sengaja tersentuh.
4. Setiap perubahan nomor langsung disimpan ke Preferences, jadi
   nomor tidak hilang saat listrik mati atau ESP32 di-restart.
5. Semua tombol memakai INPUT_PULLUP (aktif LOW) dengan debounce
   50 ms supaya satu tekanan hanya dihitung satu kali.

## Konfigurasi (di awal sketch)

- `PIN_TOMBOL_AMBIL` (13), `PIN_TOMBOL_PANGGIL` (12),
  `PIN_TOMBOL_RESET` (14) — pin tombol.
- `PIN_BUZZER` (25) — pin buzzer aktif HIGH.
- `ALAMAT_LCD_I2C` (0x27) — alamat backpack LCD; ganti ke 0x3F bila
  LCD-mu memakai alamat lain.
- `NOMOR_MAKSIMUM` (999) — nomor tertinggi sebelum berputar ke 1.
- `WAKTU_TAHAN_RESET_MS` (2000) — lama tahan tombol RESET.
- `DURASI_BUNYI_MS` (150) — durasi satu bunyi buzzer.

## Library yang dibutuhkan

| Library | Versi | Keterangan |
|---|---|---|
| LiquidCrystal_I2C | 1.1.2 | LCD 16x2 I2C (ada di folder `libraries/`) |

Preferences adalah library bawaan ESP32 core, tanpa instalasi tambahan.

## Hasil compile (terverifikasi)

- Board: ESP32 DevKit (esp32:esp32:esp32), Arduino CLI 1.6.0, ESP32 core 4.0.0
- Flash: 305.153 byte (23% dari 1.310.720 byte)
- RAM: 24.416 byte (7% dari 327.680 byte)
- Compile: sukses tanpa error (30 November 2026)
