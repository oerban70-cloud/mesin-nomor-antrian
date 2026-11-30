// Mesin Nomor Antrian — ESP32 + 3 tombol + LCD I2C + buzzer
//
// Pengunjung menekan tombol AMBIL NOMOR, nomor antrean bertambah dan
// tampil di LCD. Petugas menekan tombol PANGGIL untuk memanggil nomor
// berikutnya (buzzer berbunyi dua kali, LCD tampil "NOMOR ... SILAKAN
// MASUK"). Tombol RESET ditekan lama untuk mengembalikan nomor ke 0.
// Nomor terakhir dan nomor yang sedang dipanggil tersimpan di
// Preferences (flash), jadi tidak hilang walau listrik mati.
//
// Library yang dibutuhkan:
//   LiquidCrystal_I2C 1.1.2  (LCD 16x2 via backpack PCF8574)
//   Preferences (bawaan ESP32 core, tanpa library tambahan)

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Preferences.h>

// ---------- Konfigurasi pin ----------
const uint8_t PIN_TOMBOL_AMBIL   = 13;  // tombol "AMBIL NOMOR" -> GND
const uint8_t PIN_TOMBOL_PANGGIL = 12;  // tombol "PANGGIL" -> GND
const uint8_t PIN_TOMBOL_RESET   = 14;  // tombol "RESET" -> GND
const uint8_t PIN_BUZZER         = 25;  // buzzer aktif HIGH
const uint8_t PIN_I2C_SDA        = 21;  // SDA LCD I2C
const uint8_t PIN_I2C_SCL        = 22;  // SCL LCD I2C

// ---------- Konfigurasi perilaku ----------
const uint8_t  ALAMAT_LCD_I2C      = 0x27;  // alamat backpack LCD
const uint8_t  KOLOM_LCD           = 16;    // LCD 16 kolom
const uint8_t  BARIS_LCD           = 2;     // LCD 2 baris
const uint16_t NOMOR_MAKSIMUM      = 999;   // nomor berputar ke 1
const uint16_t WAKTU_DEBOUNCE_MS   = 50;    // anti pantulan tombol
const uint16_t WAKTU_TAHAN_RESET_MS = 2000; // tahan RESET 2 detik
const uint16_t DURASI_BUNYI_MS     = 150;   // satu bunyi buzzer
const uint16_t JEDA_ANTAR_BUNYI_MS = 150;   // jeda antar bunyi
const uint8_t  JUMLAH_BUNYI_AMBIL  = 1;     // ambil nomor: 1 bunyi
const uint8_t  JUMLAH_BUNYI_PANGGIL = 2;    // panggil: 2 bunyi
const uint8_t  JUMLAH_BUNYI_RESET  = 3;     // reset: 3 bunyi
const char*    NAMA_PREFERENCES    = "antrian";  // namespace flash

// ---------- Objek ----------
LiquidCrystal_I2C lcd(ALAMAT_LCD_I2C, KOLOM_LCD, BARIS_LCD);
Preferences prefs;

// ---------- Status ----------
uint16_t nomorTerakhir  = 0;  // nomor tertinggi yang sudah dibagikan
uint16_t nomorDipanggil = 0;  // nomor yang sedang dilayani (0 = belum ada)

// ---------- Status tombol (debounce) ----------
struct Tombol {
  uint8_t  pin;
  bool     statusTerakhir;   // HIGH = belum ditekan (INPUT_PULLUP)
  bool     statusStabil;
  uint32_t waktuPerubahanMs;
};

Tombol tombolAmbil   = {PIN_TOMBOL_AMBIL,   HIGH, HIGH, 0};
Tombol tombolPanggil = {PIN_TOMBOL_PANGGIL, HIGH, HIGH, 0};
Tombol tombolReset   = {PIN_TOMBOL_RESET,   HIGH, HIGH, 0};
uint32_t waktuMulaiTahanResetMs = 0;  // 0 = tombol RESET tidak sedang ditahan

// ---------- Tampilan LCD ----------
// Baris 1: "NOMOR ANTRIAN: 12"  |  Baris 2: "PANGGIL: 10" atau pesan panggil.
void tampilkanLayar() {
  char barisAtas[KOLOM_LCD + 1];
  char barisBawah[KOLOM_LCD + 1];
  snprintf(barisAtas, sizeof(barisAtas), "NOMOR: %u", nomorTerakhir);
  if (nomorDipanggil == 0) {
    snprintf(barisBawah, sizeof(barisBawah), "BELUM DIPANGGIL");
  } else {
    snprintf(barisBawah, sizeof(barisBawah), "PANGGIL: %u", nomorDipanggil);
  }
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(barisAtas);
  lcd.setCursor(0, 1);
  lcd.print(barisBawah);
}

// Tampilan saat nomor baru saja dipanggil (2 detik, lalu kembali normal).
void tampilkanPanggilan() {
  char barisAtas[KOLOM_LCD + 1];
  snprintf(barisAtas, sizeof(barisAtas), "NOMOR %u", nomorDipanggil);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(barisAtas);
  lcd.setCursor(0, 1);
  lcd.print("SILAKAN MASUK");
}

// ---------- Buzzer ----------
void bunyikanBuzzer(uint8_t jumlahBunyi) {
  for (uint8_t i = 0; i < jumlahBunyi; i++) {
    digitalWrite(PIN_BUZZER, HIGH);
    delay(DURASI_BUNYI_MS);
    digitalWrite(PIN_BUZZER, LOW);
    if (i + 1 < jumlahBunyi) {
      delay(JEDA_ANTAR_BUNYI_MS);
    }
  }
}

// ---------- Penyimpanan ----------
void simpanNomor() {
  prefs.putUShort("terakhir", nomorTerakhir);
  prefs.putUShort("dipanggil", nomorDipanggil);
}

void muatNomor() {
  nomorTerakhir  = prefs.getUShort("terakhir", 0);
  nomorDipanggil = prefs.getUShort("dipanggil", 0);
}

// ---------- Aksi ----------
void ambilNomor() {
  nomorTerakhir++;
  if (nomorTerakhir > NOMOR_MAKSIMUM) {
    nomorTerakhir = 1;
  }
  simpanNomor();
  tampilkanLayar();
  bunyikanBuzzer(JUMLAH_BUNYI_AMBIL);
}

void panggilNomorBerikutnya() {
  // Tidak ada nomor yang bisa dipanggil bila antrean masih kosong
  // atau semua nomor sudah dipanggil.
  if (nomorTerakhir == 0 || nomorDipanggil >= nomorTerakhir) {
    return;
  }
  nomorDipanggil++;
  simpanNomor();
  tampilkanPanggilan();
  bunyikanBuzzer(JUMLAH_BUNYI_PANGGIL);
  delay(2000);
  tampilkanLayar();
}

void resetNomor() {
  nomorTerakhir  = 0;
  nomorDipanggil = 0;
  simpanNomor();
  tampilkanLayar();
  bunyikanBuzzer(JUMLAH_BUNYI_RESET);
}

// ---------- Debounce: true bila tombol BARU SAJA ditekan ----------
// Tombol memakai INPUT_PULLUP, jadi ditekan = LOW.
bool tombolBaruDitekan(Tombol &t) {
  bool baca = digitalRead(t.pin);
  uint32_t sekarang = millis();
  if (baca != t.statusTerakhir) {
    t.waktuPerubahanMs = sekarang;
    t.statusTerakhir = baca;
  }
  if (sekarang - t.waktuPerubahanMs < WAKTU_DEBOUNCE_MS) {
    return false;
  }
  if (baca != t.statusStabil) {
    t.statusStabil = baca;
    return (baca == LOW);
  }
  return false;
}

void setup() {
  pinMode(PIN_TOMBOL_AMBIL, INPUT_PULLUP);
  pinMode(PIN_TOMBOL_PANGGIL, INPUT_PULLUP);
  pinMode(PIN_TOMBOL_RESET, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  lcd.init();
  lcd.backlight();

  prefs.begin(NAMA_PREFERENCES, false);
  muatNomor();
  tampilkanLayar();
}

void loop() {
  if (tombolBaruDitekan(tombolAmbil)) {
    ambilNomor();
  }
  if (tombolBaruDitekan(tombolPanggil)) {
    panggilNomorBerikutnya();
  }

  // Tombol RESET: hanya jalan bila ditahan terus selama 2 detik,
  // supaya tidak ter-reset karena tidak sengaja tersentuh.
  if (digitalRead(PIN_TOMBOL_RESET) == LOW) {
    if (waktuMulaiTahanResetMs == 0) {
      waktuMulaiTahanResetMs = millis();
    } else if (millis() - waktuMulaiTahanResetMs >= WAKTU_TAHAN_RESET_MS) {
      resetNomor();
      waktuMulaiTahanResetMs = 0;
      // Tunggu tombol dilepas supaya reset tidak berulang.
      while (digitalRead(PIN_TOMBOL_RESET) == LOW) {
        delay(WAKTU_DEBOUNCE_MS);
      }
    }
  } else {
    waktuMulaiTahanResetMs = 0;
  }
}
