#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include "ThingSpeak.h"

// --- Wi-Fi ve ThingSpeak Bilgileri ---
const char* ssid = "iPhone";     // Kendi Wi-Fi adınızı yazın
const char* pass = "Rt123456";   // Kendi Wi-Fi şifrenizi yazın
unsigned long myChannelNumber = 1;     // ThingSpeak kanal numaranızı buraya yazın
const char * myWriteAPIKey = "KECXSJYDH2UPO4H6";

// --- Pin Tanımlamaları ---
#define DHTPIN 4
#define DHTTYPE DHT22
#define SOIL_PIN 34
#define LDR_PIN 35

// --- Ekran ve Sensör Objeleri ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
DHT dht(DHTPIN, DHTTYPE);
WiFiClient client;

// --- Kalibrasyon ve Zamanlama ---
const int SOIL_KURU = 3000, SOIL_ISLAK = 1000;
const int LDR_KARANLIK = 3400, LDR_AYDINLIK = 500;
unsigned long lastTime = 0;
const unsigned long timerDelay = 20000; // 20 saniye

void setup() {
  Serial.begin(115200);
  dht.begin();
  
  // OLED Başlatma
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    Serial.println("SSD1306 hatas!");
    for(;;);
  }

  // Wi-Fi Bağlantısı
  WiFi.begin(ssid, pass);
  Serial.print("WiFi'ye baglaniyor...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nBaglandi!");

  ThingSpeak.begin(client);
  display.clearDisplay();
}

void loop() {
  // 1. Verileri Oku
  float sicaklik = dht.readTemperature();
  int soilHam = analogRead(SOIL_PIN);
  int ldrHam = analogRead(LDR_PIN);

  // 2. Yüzdeleme
  int soilYuzde = constrain(map(soilHam, SOIL_KURU, SOIL_ISLAK, 0, 100), 0, 100);
  int ldrYuzde = constrain(map(ldrHam, LDR_KARANLIK, LDR_AYDINLIK, 0, 100), 0, 100);

  // 3. OLED Ekranda Göster
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setCursor(0, 5);
  display.setTextSize(1);
  display.println("--- MARUL MONITOR ---");
  display.printf("\nToprak Nem : %%%d", soilYuzde);
  display.printf("\nSicaklik   : %.1f C", sicaklik);
  display.printf("\nIsik Siddet: %%%d", ldrYuzde);
  display.display();

  // 4. ThingSpeak'e Gönder (20 saniyede bir)
  if ((millis() - lastTime) > timerDelay) {
    ThingSpeak.setField(1, soilYuzde);
    if (!isnan(sicaklik)) ThingSpeak.setField(2, sicaklik);
    ThingSpeak.setField(3, ldrYuzde);

    int x = ThingSpeak.writeFields(myChannelNumber, myWriteAPIKey);
    if(x == 200) Serial.println("ThingSpeak guncellendi.");
    else Serial.println("Hata kodu: " + String(x));
    
    lastTime = millis();
  }
}