# RATIG Firmware (ESP32 Reaction Timer Fatigue)

Firmware ESP32 untuk pengujian waktu reaksi dan tingkat kelelahan (*fatigue test*) manusia menggunakan stimulus cahaya (LED) dan suara (Buzzer), dilengkapi dengan layar LCD I2C 16x2 serta komunikasi serial untuk integrasi data (PLX-DAQ / Aplikasi Golang / Android).

---

## 🚀 Fitur Utama

- **3 Mode Stimulus:**
  - **Light Mode:** Pengujian menggunakan stimulus visual (LED).
  - **Sound Mode:** Pengujian menggunakan stimulus pendengaran (Buzzer).
  - **Random Mode:** Stimulus acak antara Cahaya dan Suara.
- **Skema Pengujian (8 Trial):**
  - **Trial 1 & 2:** Tahap pengenalan / latihan (*Test Trial*).
  - **Trial 3 - 8:** Tahap pengumpulan data inti (*Data Trial*).
- **Klasifikasi Tingkat Kelelahan (Fatigue Classification):**
  - `< 150 ms`: *Invalid Result*
  - `150 - 239 ms`: **Normal**
  - `240 - 400 ms`: **Low level fatigue** (Kelelahan Tingkat Rendah)
  - `401 - 579 ms`: **Moderate fatigue** (Kelelahan Tingkat Sedang)
  - `>= 580 ms`: **High fatigue** (Kelelahan Tingkat Tinggi)
- **Monitoring & Komunikasi Data Real-Time:**
  - Menampilkan status, timer, dan hasil akhir pada LCD 16x2 dengan efek teks berjalan (*scrolling text*).
  - Mengirimkan stream data melalui Serial (Baudrate `115200`) dengan format kompatibel PLX-DAQ / Excel / Golang backend.
- **Fitur Proteksi & Pengulangan Auto-Debounce:**
  - Deteksi kesalahan tekan (*Stop Button Hold Protection*).
  - Otomatis mengulang trial jika waktu reaksi `> 1000 ms` (deteksi kesalahan/unfocused).

---

## 🛠️ Konfigurasi Pin Hardware (ESP32 Pinout)

| Komponen | Jenis | Pin ESP32 | Keterangan |
| :--- | :--- | :--- | :--- |
| **LED Pin** | Output | `GPIO 32` | Anoda LED (+) via Resistor 220Ω |
| **Buzzer Pin** | Output | `GPIO 33` | Pin Signal I/O Buzzer Module |
| **START / CONFIRM Button** | Input | `GPIO 25` | Push Button (`INPUT_PULLUP` ke GND) |
| **RESET / BACK Button** | Input | `GPIO 26` | Push Button (`INPUT_PULLUP` ke GND) |
| **STOP / REACTION Button** | Input | `GPIO 27` | Push Button (`INPUT_PULLUP` ke GND) |
| **MODE SELECTION Button** | Input | `GPIO 14` | Push Button (`INPUT_PULLUP` ke GND) |
| **LCD I2C SDA** | I2C | `GPIO 21` | Pin Data LCD 16x2 |
| **LCD I2C SCL** | I2C | `GPIO 22` | Pin Clock LCD 16x2 |

> **Alamat I2C LCD:** Default `0x27` (Ukuran 16x2)

---

## 📂 Struktur Repositori

```text
├── reaction_test_plxdaq_ganti3/
│   ├── reaction_test_plxdaq_ganti3.ino  # Kode utama Arduino / ESP32
│   └── diagram.json                     # Diagram simulasi Wokwi
├── diagram.json                         # Diagram global Wokwi
├── wokwi.toml                           # Konfigurasi project Wokwi
├── Wiring and Connection Ratig.pdf      # Panduan skematik wiring
├── ratig wiring.png                     # Diagram skema pengabelan (image)
└── README.md                            # Dokumentasi repositori
```

---

## 💻 Panduan Instalasi & Upload

1. Buka aplikasi **Arduino IDE** (atau VS Code dengan Extension PlatformIO/Arduino).
2. Pastikan Board Manager ESP32 telah terinstal:
   - Tambahkan URL ESP32 di Additional Board Manager URLs.
   - Pilih Board: **ESP32 Dev Module**.
3. Install Library yang dibutuhkan melalui Library Manager:
   - **LiquidCrystal_I2C** oleh Frank de Brabander / Marco Schwartz.
   - **Wire** (Built-in).
4. Buka file `reaction_test_plxdaq_ganti3/reaction_test_plxdaq_ganti3.ino`.
5. Hubungkan ESP32 ke komputer via Kabel USB Data.
6. Pilih Port COM yang sesuai dan set Baudrate Serial Monitor ke `115200`.
7. Klik **Upload**.

---

## ⚡ Simulasi di Wokwi

Proyek ini telah dilengkapi dengan konfigurasi Wokwi. Anda dapat mensimulasikannya secara langsung tanpa hardware fisik dengan menginstal ekstensi Wokwi di VS Code dan membuka file `diagram.json`.

---

## 📄 Lisensi

Proyek ini dibuat untuk kebutuhan pengujian reaksi & fatigue (RATIG System).
