# Alarm Parking IoT (Smart Parking Assistant)

Proyek UAS Internet of Things (Semester 7) berupa prototipe asisten parkir pintar berbasis **ESP32 DevKit V1** (skala mobil mainan) dengan monitoring jarak real-time melalui **LCD 16x2 I2C**, peringatan suara bertingkat via **Buzzer MH-FMD**, serta **Web Server lokal** untuk kontrol jarak jauh dalam satu jaringan Wi-Fi.

## Anggota Kelompok
- **Herdaffa Parama Putra** (NIM: 230103007)
- **Tia Nabila** (NIM: 230103026)

## Fitur Utama
- **Deteksi Jarak Ultrasonik (HC-SR04):** Pembacaan jarak objek secara non-blocking (`millis()`).
- **3 Zona Status Parkir (Skala Mainan):**
  - `STOP!` (<= 6 cm, dapat diatur 3–25 cm via web): Buzzer bunyi terus-menerus.
  - `HATI-HATI` (6–20 cm): Buzzer berbunyi putus-putus semakin cepat saat mendekat.
  - `AMAN` (> 20 cm): Buzzer mati.
- **Mode Standby LCD Otomatis:** Jika kendaraan menjauh dan status `AMAN` bertahan selama 3 detik, LCD otomatis beralih ke mode `STANDBY` dan menampilkan alamat IP Web Server.
- **Web Server Lokal (Wi-Fi STA):** Menampilkan jarak dan status secara real-time, tombol **Mute/Unmute Buzzer**, serta slider **Batas Bahaya (STOP)**.

## Daftar Komponen & Skema Pin (Wiring)

| Komponen | Pin Modul | Pin ESP32 DevKit V1 | Keterangan |
| :--- | :--- | :--- | :--- |
| **Sensor HC-SR04** | VCC / GND | VIN (5V) / GND | Catu daya 5V |
| **Sensor HC-SR04** | TRIG | D4 (GPIO 4) | Trigger ultrasonik |
| **Sensor HC-SR04** | ECHO | D18 (GPIO 18) | Melalui pembagi tegangan 3x resistor 10k Ohm |
| **LCD 16x2 I2C** | VCC / GND | VIN (5V) / GND | Catu daya 5V |
| **LCD 16x2 I2C** | SDA / SCL | D19 / D21 | Auto-scan alamat I2C (`0x27` / `0x3F`) |
| **Buzzer MH-FMD** | VCC / GND | 3V3 / GND | Active-LOW |
| **Buzzer MH-FMD** | I/O | D33 (GPIO 33) | Kontrol suara bertingkat |

## Library yang Dibutuhkan (Arduino IDE)
- Board Package: **ESP32 by Espressif Systems**
- Library: **LiquidCrystal I2C** (by Frank de Brabander)
- Library bawaan ESP32: `WiFi.h`, `WebServer.h`, `Wire.h`

## Cara Menjalankan
1. Buka file `alarm_parking.ino` menggunakan Arduino IDE.
2. Ubah variabel `WIFI_SSID` dan `WIFI_PASS` dengan nama serta password Wi-Fi 2.4 GHz (atau Hotspot HP saat demo).
3. Pilih board **DOIT ESP32 DEVKIT V1** dan port COM yang sesuai, lalu klik **Upload**.
4. Buka Serial Monitor (`115200` baud) atau lihat layar LCD saat mode `STANDBY` untuk mengetahui alamat IP ESP32.
5. Hubungkan HP/laptop ke Wi-Fi yang sama, lalu buka `http://<IP-ESP32>` di browser.