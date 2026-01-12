#include <Arduino.h>
#include <DHT.h>

// DHT ayarları
#define DHTPIN  4        // DHT22 data pini (ESP32 GPIO 4 - istersen değiştir)
#define DHTTYPE DHT22    // Sensör tipi

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("DHT22 sicaklik okuma ornegi...");
  dht.begin();
}

void loop() {
  // DHT22 yavas bir sensör, çok sık okuma yapma (2s aralik iyi)
  float temperature = dht.readTemperature(); // default: Celcius

  // Okuma hatasi kontrolü
  if (isnan(temperature)) {
    Serial.println("DHT22 okuma hatasi!");
  } else {
    Serial.print("Sicaklik: ");
    Serial.print(temperature);
    Serial.println(" °C");
  }

  delay(2000); // 2 saniyede bir ölçüm
}
