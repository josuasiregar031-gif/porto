// ALINE Bed: ESP32 + 1 saklar tekan
// Saklar: satu kaki ke GPIO 4, kaki lain ke GND. LED bawaan: GPIO 2.
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

const char* WIFI_SSID = "NAMA_WIFI";      // WiFi 2,4 GHz
const char* WIFI_PASS = "SANDI_WIFI";
const char* KODE_RS   = "KODE_RS";        // lihat di panel RS pada web ALINE
const char* BED_ID    = "igdbed1";     // unik per bed, huruf kecil tanpa spasi
const char* RUANG     = "IGD";         // IGD, ICU, HCU, Rawat Inap, Isolasi, atau Lainnya
const char* BED_NAMA  = "Bed 1";
const char* DB_URL    = "https://aline-26899-default-rtdb.asia-southeast1.firebasedatabase.app";

const int PIN_SAKLAR = 4, PIN_LED = 2;
bool terisi = false, bacaanTerakhir = false, perluKirim = true;
unsigned long waktuBerubah = 0, kirimTerakhir = 0, cobaTerakhir = 0;

bool kirim() {
  WiFiClientSecure client;
  client.setInsecure();                   // cukup untuk prototipe (sertifikat tidak diperiksa)
  HTTPClient http;
  String url = String(DB_URL) + "/bed/" + KODE_RS + "/" + BED_ID + ".json";
  if (!http.begin(client, url)) return false;
  http.addHeader("Content-Type", "application/json");
  String body = String("{\"nama\":\"") + BED_NAMA + "\",\"ruangAlat\":\"" + RUANG + "\",\"sensor\":" +
                (terisi ? "true" : "false") + ",\"seen\":{\".sv\":\"timestamp\"}}";
  int kode = http.PATCH(body);
  Serial.printf("Kirim %s -> HTTP %d\n", terisi ? "TERISI" : "KOSONG", kode);
  http.end();
  return kode == 200;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_SAKLAR, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
}

void loop() {
  bool baca = digitalRead(PIN_SAKLAR) == LOW;        // LOW = tertekan
  if (baca != bacaanTerakhir) { bacaanTerakhir = baca; waktuBerubah = millis(); }
  if (baca != terisi && millis() - waktuBerubah > 2000) {  // stabil 2 detik
    terisi = baca;
    perluKirim = true;
  }
  digitalWrite(PIN_LED, terisi);

  bool detakJantung = millis() - kirimTerakhir > 20000;    // kabar tiap 20 detik
  if (WiFi.status() == WL_CONNECTED && (perluKirim || detakJantung) && millis() - cobaTerakhir > 3000) {
    cobaTerakhir = millis();
    if (kirim()) { perluKirim = false; kirimTerakhir = millis(); }
  }
  delay(20);
}
