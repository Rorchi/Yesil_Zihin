#include <Arduino.h>

// LDR Analog çıkışı ESP32'nin 35. pinine bağlı
const int PIN_LDR = 35; 

void setup() {
  // Verileri bilgisayardan izlemek için seri haberleşme hızı
  Serial.begin(115200);
  
  // LDR pinini giriş olarak tanımlıyoruz
  pinMode(PIN_LDR, INPUT);

  Serial.println("LDR Deger Okuma Baslatildi...");
}

void loop() {
  // LDR'den analog veriyi oku (ESP32 için 0 - 4095 arası)
  int isikDegeri = analogRead(PIN_LDR);

  // Sadece veriyi ekrana bas
  Serial.print("LDR Degeri: ");
  Serial.println(isikDegeri);

  // Ekranın çok hızlı akmaması için 200ms bekleme
  delay(200);
}