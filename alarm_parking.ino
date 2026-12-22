// Commit 1: Setup awal pembacaan jarak sensor ultrasonik HC-SR04 (skala mobil mainan)

#define TRIG_PIN 4   // D4
#define ECHO_PIN 18  // D18 (melalui pembagi tegangan 3x resistor 10k ohm)

float jarakSaatIni = -1.0;
int batasBahaya = 6;              // cm (STOP <= 6 cm)
const int RENTANG_HATI_HATI = 14; // Zona HATI-HATI: 6 - 20 cm
String statusParkir = "AMAN";

unsigned long lastSensorMs = 0;
unsigned long lastSerialMs = 0;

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

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  Serial.println("\n=== Alarm Parking IoT: Commit 1 (HC-SR04) ===");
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

  if (sekarang - lastSerialMs >= 1000) {
    lastSerialMs = sekarang;
    Serial.printf("Jarak: %.1f cm | Status: %s\n", jarakSaatIni, statusParkir.c_str());
  }
}