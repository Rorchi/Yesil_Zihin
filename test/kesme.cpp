#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include "ThingSpeak.h"

// --- Ayarlar ---
#define PIN_MOR_LED 26
#define PIN_BUZZER  13
#define BUTON_KESME 18
#define DHTPIN 4
#define SOIL_PIN 34
#define LDR_PIN 35

DHT dht(DHTPIN, DHT22);
WebServer server(80);
WiFiClient client;
Adafruit_SSD1306 display(128, 64, &Wire, -1);

// Durum Değişkenleri
volatile bool bakimTetiklendi = false;
bool bakimModuAktif = false;
unsigned long bakimBaslangicMs = 0;
unsigned long sonBasmaZamani = 0;
unsigned long ekranGuncellemeMs = 0;
unsigned long lastThingSpeak = 0;

void IRAM_ATTR bakimKesmesi() {
  unsigned long suAn = millis();
  if (suAn - sonBasmaZamani > 500) { 
    bakimTetiklendi = true;
    sonBasmaZamani = suAn;
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("Sistem Baslatiliyor...");

  pinMode(PIN_MOR_LED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(BUTON_KESME, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BUTON_KESME), bakimKesmesi, FALLING);

  dht.begin();
  
  // Ekran başlatma hatası kodu kilitlemesin
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED Bulunamadi!");
  }

  WiFi.begin("iPhone", "Rt123456");
  ThingSpeak.begin(client);
  server.on("/", []() { server.send(200, "text/html", "<h1>Yesil Zihin Web Server Aktif</h1>"); });
  server.begin();
}

void loop() {
  server.handleClient();

  // 1. BAKIM MODU GİRİŞ KONTROLÜ
  if (bakimTetiklendi && !bakimModuAktif) {
    bakimModuAktif = true;
    bakimTetiklendi = false;
    bakimBaslangicMs = millis();
    digitalWrite(PIN_MOR_LED, LOW);
    Serial.println("Bakim Modu Basladi");
  }

  // 2. BAKIM SÜRECİ (NON-BLOCKING)
  if (bakimModuAktif) {
    unsigned long gecenSure = (millis() - bakimBaslangicMs) / 1000;
    int kalanSure = 30 - gecenSure;

    if (kalanSure > 0) {
      if (millis() - ekranGuncellemeMs > 500) { // Ekranı saniyede 2 kez tazele
        display.clearDisplay();
        display.setTextSize(2);
        display.setCursor(20, 0); display.println("BAKIMDA");
        display.setTextSize(4);
        display.setCursor(40, 25); display.println(kalanSure);
        display.display();
        ekranGuncellemeMs = millis();
        
        if (kalanSure <= 5) { // Son 5 sn buzzer
          digitalWrite(PIN_BUZZER, HIGH);
          delay(50); // Çok kısa bip
          digitalWrite(PIN_BUZZER, LOW);
        }
      }
    } else {
      bakimModuAktif = false;
      Serial.println("Bakim Bitti");
    }
  } 
  // 3. NORMAL ÇALIŞMA MODU
  else {
    if (millis() - ekranGuncellemeMs > 2000) { // 2 saniyede bir veri oku
      float t = dht.readTemperature();
      int sY = constrain(map(analogRead(SOIL_PIN), 3000, 1000, 0, 100), 0, 100);
      int lY = constrain(map(analogRead(LDR_PIN), 3400, 500, 0, 100), 0, 100);

      display.clearDisplay();
      display.setTextSize(1);
      display.setTextColor(WHITE);
      display.setCursor(0, 0);
      display.println("   YESIL ZIHIN");
      display.println("---------------------");
      display.printf("Toprak Nem: %%%d\n\n", sY);
      display.printf("Sicaklik  : %.1f C\n\n", t);
      display.printf("Isik Siddet: %%%d", lY);
      display.display();
      ekranGuncellemeMs = millis();

      // ThingSpeak (20 saniyede bir)
      if (millis() - lastThingSpeak > 20000) {
        ThingSpeak.setField(1, sY);
        ThingSpeak.setField(2, t);
        ThingSpeak.setField(3, lY);
        ThingSpeak.writeFields(1, "KECXSJYDH2UPO4H6");
        lastThingSpeak = millis();
      }
    }
  }
}