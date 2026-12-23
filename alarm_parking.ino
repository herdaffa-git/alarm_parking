// Commit 2: Tambah tampilan jarak dan status pada LCD 16x2 I2C (auto-scan alamat)

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ================= KONFIGURASI PIN =================
#define TRIG_PIN 4   // D4
#define ECHO_PIN 18  // D18 (lewat pembagi tegangan 3x 10k ohm)
#define SDA_PIN  19  // D19
#define SCL_PIN  21  // D21

// ================= OBJEK & VARIABEL =================
LiquidCrystal_I2C* lcd = nullptr;

float jarakSaatIni = -1.0;
int batasBahaya = 6;              // cm (skala mainan)
const int RENTANG_HATI_HATI = 14; // Zona HATI-HATI = batasBahaya + 14 cm (6 - 20 cm)
String statusParkir = "AMAN";

unsigned long lastSensorMs = 0;
unsigned long lastLcdMs = 0;
unsigned long lastSerialMs = 0;

// ================= FUNGSI SENSOR & LCD =================
byte cariAlamatI2C() {
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      return addr;
    }
  }
  return 0;
}

float bacaJarakCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long durasi = pulseIn(ECHO_PIN, HIGH, 25000);
  if (durasi == 0) return -1.0;
  return (durasi * 0.0343) / 2.0;
}

void updateLCD() {
  if (lcd == nullptr) return;

  char baris1[17];
  char baris2[17];

  if (jarakSaatIni < 0) {
    snprintf(baris1, sizeof(baris1), "Jarak: --- cm   ");
  } else {
    snprintf(baris1, sizeof(baris1), "Jarak:%5.1f cm  ", jarakSaatIni);
  }
  snprintf(baris2, sizeof(baris2), "%-10s B:%2d ", statusParkir.c_str(), batasBahaya);

  lcd->setCursor(0, 0);
  lcd->print(baris1);
  lcd->setCursor(0, 1);
  lcd->print(baris2);
}

// ================= SETUP & LOOP =================
void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  Wire.begin(SDA_PIN, SCL_PIN);
  byte alamat = cariAlamatI2C();
  if (alamat != 0) {
    lcd = new LiquidCrystal_I2C(alamat, 16, 2);
    lcd->init();
    lcd->backlight();
    lcd->setCursor(0, 0);
    lcd->print("Alarm Parking   ");
    lcd->setCursor(0, 1);
    lcd->print("LCD Siap...     ");
    Serial.printf("\n[LCD] OK di 0x%X\n", alamat);
  } else {
    Serial.println("\n[LCD] Tidak terdeteksi! Cek D19(SDA) & D21(SCL).");
  }

  delay(1000);
}

void loop() {
  unsigned long sekarang = millis();

  if (sekarang - lastSensorMs >= 120) {
    lastSensorMs = sekarang;
    jarakSaatIni = bacaJarakCm();

    int batasHatiHati = batasBahaya + RENTANG_HATI_HATI;
    if (jarakSaatIni < 0 || jarakSaatIni > batasHatiHati) {
      statusParkir = "AMAN";
    } else if (jarakSaatIni <= batasBahaya) {
      statusParkir = "STOP!";
    } else {
      statusParkir = "HATI-HATI";
    }
  }

  if (sekarang - lastLcdMs >= 250) {
    lastLcdMs = sekarang;
    updateLCD();
  }

  if (sekarang - lastSerialMs >= 1000) {
    lastSerialMs = sekarang;
    Serial.printf("Jarak: %.1f cm | Status: %s\n", jarakSaatIni, statusParkir.c_str());
  }
}