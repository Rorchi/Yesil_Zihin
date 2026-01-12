#include <Arduino.h>

const int SOIL_PIN = 34;   // Kapasitif toprak nem sensörünün AOUT'u buraya

// Bu iki değeri KALİBRASYONDAN SONRA güncelleyeceksin:
// İlk önce ham değerleri okuyup kendin ölçeceksin.
int DRY_VALUE = 4000;      // Tamamen kuru iken (veya kuru toprağa saplayınca) gördüğün ADC değeri
int WET_VALUE = 1000;      // Çok ıslak iken (nemli/toprak suya yakın) gördüğün ADC değeri

// Ham okumayı biraz düzgünleştirmek için kaç örnek alalım?
const int NUM_SAMPLES = 10;

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("Kapasitif toprak nem sensoru okuma...");

  // ESP32 ADC yapılandırması
  analogReadResolution(12);                       // 0–4095 arasi
  analogSetPinAttenuation(SOIL_PIN, ADC_11db);   // 0–3.3V civari icin uygun
}

int readSoilRaw() {
  long sum = 0;
  for (int i = 0; i < NUM_SAMPLES; i++) {
    sum += analogRead(SOIL_PIN);
    delay(5);
  }
  return sum / NUM_SAMPLES;
}

int mapSoilToPercent(int raw) {
  // DRY_VALUE ve WET_VALUE'yi kalibrasyon sonrasi ayarlayacaksin
  // Çoğunlukla ham değer KURUDA daha yüksek, ISLAKTA daha düşük olur.
  // Biz: DRY -> %0, WET -> %100 olsun diyoruz.

  // Güvenlik icin sinirla
  if (raw > DRY_VALUE) raw = DRY_VALUE;
  if (raw < WET_VALUE) raw = WET_VALUE;

  // KURU (DRY_VALUE)  →  0%
  // ISLAK (WET_VALUE) →  100%
  int percent = map(raw, DRY_VALUE, WET_VALUE, 0, 100);

  // map ters yönde ise (sensör ters çalışıyorsa)
  // int percent = map(raw, WET_VALUE, DRY_VALUE, 0, 100);

  // Sınırla
  if (percent < 0)   percent = 0;
  if (percent > 100) percent = 100;

  return percent;
}

void loop() {
  int raw = readSoilRaw();
  int percent = mapSoilToPercent(raw);

  Serial.print("Ham ADC: ");
  Serial.print(raw);
  Serial.print("   Nem: ");
  Serial.print(percent);
  Serial.println(" %");

  delay(1000);
}
