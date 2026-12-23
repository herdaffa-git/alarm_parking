// Commit 5 (Final): Tambah kontrol Mute Buzzer dan slider batas bahaya di web

#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ================= KONFIGURASI PIN =================
#define TRIG_PIN   4   // D4
#define ECHO_PIN   18  // D18 (lewat pembagi tegangan 3x 10k ohm)
#define BUZZER_PIN 33  // D33 (MH-FMD)
#define SDA_PIN    19  // D19
#define SCL_PIN    21  // D21

// false = Active Buzzer (bunyi pakai LOW biasa)
// Ubah ke true jika buzzer hanya bunyi "klik" dan tidak bersuara (tipe Passive)
#define BUZZER_PASSIVE false
#define BUZZER_FREQ    4000

// ================= KONFIGURASI WI-FI RUMAH (2.4 GHz) =================
const char* WIFI_SSID = "NAMA_WIFI_RUMAH";
const char* WIFI_PASS = "PASSWORD_WIFI_RUMAH";

// ================= OBJEK & VARIABEL =================
WebServer server(80);
LiquidCrystal_I2C* lcd = nullptr;

float jarakSaatIni = -1.0;
int batasBahaya = 6;                         // cm (skala mainan, range web 3 - 25 cm)
const int RENTANG_HATI_HATI = 14;            // Zona HATI-HATI = batasBahaya + 14 cm (6 - 20 cm)
const unsigned long DELAY_STANDBY_MS = 3000; // Jeda 3 detik di tulisan AMAN sebelum STANDBY

bool isMuted = false;
String statusParkir = "AMAN";
String ipLokal = "Belum Konek";

bool modeStandby = true;                     // Awal nyala langsung siap di mode standby
unsigned long waktuMulaiAman = 0;

unsigned long lastSensorMs = 0;
unsigned long lastLcdMs = 0;
unsigned long lastSerialMs = 0;
unsigned long lastBeepMs = 0;
bool buzzerSedangNyala = false;
bool faseBeepAktif = false;

// ================= FUNGSI BUZZER =================
void setBuzzer(bool nyala) {
  if (nyala == buzzerSedangNyala) return;
  buzzerSedangNyala = nyala;

  if (BUZZER_PASSIVE) {
    if (nyala) {
      tone(BUZZER_PIN, BUZZER_FREQ);
    } else {
      noTone(BUZZER_PIN);
      digitalWrite(BUZZER_PIN, HIGH);
    }
  } else {
    digitalWrite(BUZZER_PIN, nyala ? LOW : HIGH);
  }
}

void updateBuzzer() {
  if (isMuted || jarakSaatIni < 0) {
    faseBeepAktif = false;
    setBuzzer(false);
    return;
  }

  int batasHatiHati = batasBahaya + RENTANG_HATI_HATI;

  if (jarakSaatIni <= batasBahaya) {
    setBuzzer(true);
  } else if (jarakSaatIni <= batasHatiHati) {
    unsigned long sekarang = millis();
    int jedaMati = map((int)jarakSaatIni, batasBahaya, batasHatiHati, 60, 450);
    jedaMati = constrain(jedaMati, 60, 450);

    if (faseBeepAktif && (sekarang - lastBeepMs >= 70)) {
      faseBeepAktif = false;
      lastBeepMs = sekarang;
      setBuzzer(false);
    } else if (!faseBeepAktif && (sekarang - lastBeepMs >= (unsigned long)jedaMati)) {
      faseBeepAktif = true;
      lastBeepMs = sekarang;
      setBuzzer(true);
    }
  } else {
    faseBeepAktif = false;
    setBuzzer(false);
  }
}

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

  if (modeStandby) {
    // MODE STANDBY: Tampilkan status standby & alamat IP
    snprintf(baris1, sizeof(baris1), "%-16s", isMuted ? "STANDBY [MUTE]" : "STANDBY [ACTIVE]");
    snprintf(baris2, sizeof(baris2), "%-16s", ipLokal.c_str());
  } else {
    // MODE AKTIF (termasuk jeda 3 detik saat status AMAN)
    if (jarakSaatIni < 0) {
      snprintf(baris1, sizeof(baris1), "Jarak: --- cm %s", isMuted ? " M" : "  ");
    } else {
      snprintf(baris1, sizeof(baris1), "Jarak:%5.1f cm%s", jarakSaatIni, isMuted ? " M" : "  ");
    }
    snprintf(baris2, sizeof(baris2), "%-10s B:%2d ", statusParkir.c_str(), batasBahaya);
  }

  lcd->setCursor(0, 0);
  lcd->print(baris1);
  lcd->setCursor(0, 1);
  lcd->print(baris2);
}

// ================= HALAMAN WEB SERVER =================
const char HTML_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Smart Parking Assistant</title>
  <style>
    body { font-family: Arial, sans-serif; background: #121212; color: #f1f1f1; text-align: center; margin: 0; padding: 20px; }
    .card { max-width: 400px; margin: auto; background: #1e1e1e; padding: 20px; border-radius: 14px; box-shadow: 0 4px 15px rgba(0,0,0,0.4); }
    h2 { margin-top: 0; font-size: 1.3rem; }
    .jarak { font-size: 3.2rem; font-weight: bold; margin: 12px 0; }
    .badge { display: inline-block; padding: 8px 20px; border-radius: 20px; font-weight: bold; font-size: 1.1rem; margin-bottom: 18px; }
    .AMAN { background: #1b5e20; color: #a5d6a7; }
    .HATI-HATI { background: #f57f17; color: #fff8e1; }
    .STOP { background: #b71c1c; color: #ffcdd2; }
    .panel { background: #2a2a2a; padding: 14px; border-radius: 10px; margin-top: 14px; }
    button { width: 100%; padding: 12px; border: none; border-radius: 8px; font-size: 1rem; font-weight: bold; cursor: pointer; }
    .btn-mute { background: #1976d2; color: white; }
    .btn-muted { background: #616161; color: #eee; }
    input[type=range] { width: 100%; margin: 10px 0; }
  </style>
</head>
<body>
  <div class="card">
    <h2>Smart Parking IoT</h2>
    <div id="jarak" class="jarak">-- cm</div>
    <div id="status" class="badge AMAN">MEMUAT...</div>

    <div class="panel">
      <button id="btnMute" class="btn-mute" onclick="toggleMute()">Mute Buzzer</button>
    </div>

    <div class="panel">
      <div>Batas Bahaya (STOP): <strong id="valBatas">6</strong> cm</div>
      <input type="range" id="sliderBatas" min="3" max="25" value="6" onchange="ubahBatas(this.value)" oninput="document.getElementById('valBatas').innerText=this.value">
    </div>
  </div>

  <script>
    async function refreshData() {
      try {
        const res = await fetch('/data');
        const d = await res.json();
        document.getElementById('jarak').innerText = d.jarak < 0 ? '--- cm' : d.jarak.toFixed(1) + ' cm';
        const st = document.getElementById('status');
        st.innerText = d.status;
        st.className = 'badge ' + (d.status === 'STOP!' ? 'STOP' : d.status);

        const btn = document.getElementById('btnMute');
        btn.innerText = d.muted ? 'Unmute Buzzer (Mati)' : 'Mute Buzzer (Aktif)';
        btn.className = d.muted ? 'btn-muted' : 'btn-mute';

        if (document.activeElement.id !== 'sliderBatas') {
          document.getElementById('sliderBatas').value = d.batas;
          document.getElementById('valBatas').innerText = d.batas;
        }
      } catch (e) {}
    }

    async function toggleMute() {
      await fetch('/mute');
      refreshData();
    }

    async function ubahBatas(val) {
      await fetch('/set?batas=' + val);
      refreshData();
    }

    setInterval(refreshData, 250);
    refreshData();
  </script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send(200, "text/html", HTML_PAGE);
}

void handleData() {
  String json = "{";
  json += "\"jarak\":" + String(jarakSaatIni, 1) + ",";
  json += "\"status\":\"" + statusParkir + "\",";
  json += "\"muted\":" + String(isMuted ? "true" : "false") + ",";
  json += "\"batas\":" + String(batasBahaya);
  json += "}";
  server.send(200, "application/json", json);
}

void handleMute() {
  isMuted = !isMuted;
  server.send(200, "text/plain", isMuted ? "MUTED" : "UNMUTED");
}

void handleSetBatas() {
  if (server.hasArg("batas")) {
    batasBahaya = constrain(server.arg("batas").toInt(), 3, 25);
  }
  server.send(200, "text/plain", String(batasBahaya));
}

// ================= SETUP & LOOP =================
void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, HIGH);

  Wire.begin(SDA_PIN, SCL_PIN);
  byte alamat = cariAlamatI2C();
  if (alamat != 0) {
    lcd = new LiquidCrystal_I2C(alamat, 16, 2);
    lcd->init();
    lcd->backlight();
    lcd->setCursor(0, 0);
    lcd->print("Konek Wi-Fi...  ");
    lcd->setCursor(0, 1);
    lcd->print("Mohon tunggu    ");
    Serial.printf("\n[LCD] OK di 0x%X\n", alamat);
  } else {
    Serial.println("\n[LCD] Tidak terdeteksi! Cek D19(SDA) & D21(SCL).");
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Menyambungkan ke ");
  Serial.print(WIFI_SSID);

  unsigned long mulaiKonek = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - mulaiKonek < 15000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    ipLokal = WiFi.localIP().toString();
    Serial.println("\n[Wi-Fi] Tersambung!");
    Serial.print("Buka Web di: http://");
    Serial.println(ipLokal);
  } else {
    ipLokal = "Wi-Fi Gagal!";
    Serial.println("\n[Wi-Fi] Gagal konek (cek SSID/password & pastikan 2.4 GHz).");
  }

  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/mute", handleMute);
  server.on("/set", handleSetBatas);
  server.begin();
}

void loop() {
  server.handleClient();

  unsigned long sekarang = millis();

  if (sekarang - lastSensorMs >= 120) {
    lastSensorMs = sekarang;
    jarakSaatIni = bacaJarakCm();

    int batasHatiHati = batasBahaya + RENTANG_HATI_HATI;
    if (jarakSaatIni < 0 || jarakSaatIni > batasHatiHati) {
      statusParkir = "AMAN";

      // Mulai hitung jeda menuju STANDBY jika sebelumnya sedang aktif
      if (!modeStandby) {
        if (waktuMulaiAman == 0) {
          waktuMulaiAman = sekarang;
        } else if (sekarang - waktuMulaiAman >= DELAY_STANDBY_MS) {
          modeStandby = true;
        }
      }
    } else {
      // Objek terdeteksi: keluar dari standby dan reset timer
      modeStandby = false;
      waktuMulaiAman = 0;

      if (jarakSaatIni <= batasBahaya) {
        statusParkir = "STOP!";
      } else {
        statusParkir = "HATI-HATI";
      }
    }
  }

  updateBuzzer();

  if (sekarang - lastLcdMs >= 250) {
    lastLcdMs = sekarang;
    updateLCD();
  }

  if (sekarang - lastSerialMs >= 1000) {
    lastSerialMs = sekarang;
    Serial.printf("IP: %s | Jarak: %.1f cm | Status: %s | Standby: %s\n",
                  ipLokal.c_str(), jarakSaatIni, statusParkir.c_str(), modeStandby ? "YA" : "TIDAK");
  }
}

--- AKHIR KODE COMMIT 5 ---