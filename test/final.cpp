#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include "ThingSpeak.h"

// --- Ayarlar ---
const char* ssid = "iPhone";                // Senin WiFi adın
const char* pass = "Rt123456";              // Senin WiFi şifren
unsigned long myChannelNumber = 1;          // ThingSpeak Kanal numaran (Sayı olmalı)
const char * myWriteAPIKey = "KECXSJYDH2UPO4H6"; // ThingSpeak API Key

// --- Pin Tanımlamaları ---
#define PIN_MOR_LED 26
#define PIN_FAN     27
#define PIN_ISITICI 32
#define PIN_POMPA   25
#define PIN_BUZZER  13
#define BUTON_KESME 18
#define DHTPIN      4
#define SOIL_PIN    34
#define LDR_PIN     35

// --- PWM Ayarları (ESP32 için) ---
const int pwmFreq = 5000;    // 5 kHz frekans
const int pwmResolution = 8; // 8 bit çözünürlük (0-255 arası)

// PWM Kanal Tanımlamaları
const int fanChannel = 0;
const int heatChannel = 1;
const int pumpChannel = 2;

// --- GÜÇ AYARLARI (0-255 arası) ---
const int HEAT_POWER = 128;  // %50 GÜÇ (PLA'yı korumak için 70 derece yerine daha düşük ısı sağlar)
const int FAN_POWER = 255;   // %100 GÜÇ (İhtiyaca göre düşürülebilir)
const int PUMP_POWER = 255;  // %100 GÜÇ

// --- Histerezi Eşik Değerleri ---
const float TEMP_FAN_ON = 25.5;    
const float TEMP_FAN_OFF = 23.5;   
const float TEMP_HEAT_ON = 18.0;   
const float TEMP_HEAT_OFF = 20.0;  
const int   SOIL_PUMP_ON = 40;     
const int   SOIL_PUMP_OFF = 55;    

DHT dht(DHTPIN, DHT22);
WebServer server(80);
WiFiClient client;
Adafruit_SSD1306 display(128, 64, &Wire, -1);

volatile bool bakimTetiklendi = false;
bool bakimModuAktif = false;
bool ledDurum = false;
unsigned long bakimBaslangicMs = 0;
unsigned long sonBasmaZamani = 0;
unsigned long ekranGuncellemeMs = 0;
unsigned long lastThingSpeak = 0;
bool ipYazdirildi = false;

bool fanState = false;
bool heatState = false;
bool pumpState = false;

void IRAM_ATTR bakimKesmesi() {
  unsigned long suAn = millis();
  if (suAn - sonBasmaZamani > 1000) { 
    bakimTetiklendi = true;
    sonBasmaZamani = suAn;
  }
}

void melodiBaslat() {
  int notalar[] = {1300, 1700, 2100}; 
  for (int i = 0; i < 3; i++) {
    tone(PIN_BUZZER, notalar[i], 150);
    delay(200);
  }
  noTone(PIN_BUZZER);
}

void melodiBitir() {
  int notalar[] = {2100, 1700, 1300}; 
  for (int i = 0; i < 3; i++) {
    tone(PIN_BUZZER, notalar[i], 150);
    delay(200);
  }
  noTone(PIN_BUZZER);
}

String getHTML() {
  float temp = dht.readTemperature();
  int soilYuzde = constrain(map(analogRead(SOIL_PIN), 3000, 1000, 0, 100), 0, 100);
  int ldrYuzde = constrain(map(analogRead(LDR_PIN), 3400, 500, 0, 100), 0, 100);

  String html = "<!DOCTYPE html><html lang='tr'><head><meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<title>Yeşil Zihin</title>";
  html += "<style>";
  html += "body { font-family: Arial, sans-serif; background-color: #f4f4f4; display: flex; flex-direction: column; align-items: center; padding: 20px; }";
  html += ".header { background-color: #82E061; color: white; padding: 15px 60px; border-radius: 30px; font-weight: bold; font-size: 24px; margin-bottom: 30px; box-shadow: 0 4px 6px rgba(0,0,0,0.1); }";
  html += ".card { background-color: #BDBFC1; width: 300px; padding: 20px; border-radius: 20px; margin-bottom: 20px; font-size: 18px; color: #333; box-shadow: 0 4px 6px rgba(0,0,0,0.1); }";
  html += ".label { font-weight: bold; margin-bottom: 5px; }";
  html += ".btn-mor { display: inline-block; background-color: #8E44AD; color: white; padding: 15px 40px; border-radius: 15px; text-decoration: none; font-weight: bold; margin-bottom: 20px; font-size: 18px; box-shadow: 0 4px 6px rgba(0,0,0,0.2); }";
  html += ".alert { color: red; font-weight: bold; padding: 20px; background: white; border-radius: 15px; border: 2px solid red; margin-bottom: 20px; }";
  html += "</style></head><body>";
  
  html += "<div class='header'>YEŞİL ZİHİN</div>";
  if(bakimModuAktif) {
    html += "<div class='alert'>⚠️ SİSTEM BAKIMDA</div>";
  } else {
    html += "<a href='/toggle' class='btn-mor'>MOR LED: " + String(ledDurum ? "KAPAT" : "AÇ") + "</a>";
  }
  html += "<div class='card'><div class='label'>Toprak Nem Orani:</div> %" + String(soilYuzde) + "</div>";
  html += "<div class='card'><div class='label'>Isik Şiddeti:</div> %" + String(ldrYuzde) + "</div>";
  html += "<div class='card'><div class='label'>Sicaklik:</div> " + String(temp, 1) + " °C</div>";
  html += "<div style='font-size: 80px;'>🥬</div>"; 
  html += "<p style='color: #888; font-weight: bold;'>Lettuce</p>";
  html += "</body></html>";
  return html;
}

void setup() {
  Serial.begin(115200);
  
  // PWM Kanallarının Kurulumu
  ledcSetup(fanChannel, pwmFreq, pwmResolution);
  ledcAttachPin(PIN_FAN, fanChannel);
  
  ledcSetup(heatChannel, pwmFreq, pwmResolution);
  ledcAttachPin(PIN_ISITICI, heatChannel);
  
  ledcSetup(pumpChannel, pwmFreq, pwmResolution);
  ledcAttachPin(PIN_POMPA, pumpChannel);

  pinMode(PIN_MOR_LED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(BUTON_KESME, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BUTON_KESME), bakimKesmesi, FALLING);

  dht.begin();
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) Serial.println("OLED Hatasi!");
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.display();

  WiFi.begin(ssid, pass); 
  ThingSpeak.begin(client);
  
  server.on("/", []() { server.send(200, "text/html", getHTML()); });
  server.on("/toggle", []() {
    if(!bakimModuAktif) {
      ledDurum = !ledDurum;
      digitalWrite(PIN_MOR_LED, ledDurum ? HIGH : LOW);
    }
    server.sendHeader("Location", "/");
    server.send(303);
  });
  server.begin();
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    server.handleClient();
    if (!ipYazdirildi) {
      Serial.print("Baglandi! IP: ");
      Serial.println(WiFi.localIP());
      ipYazdirildi = true;
    }
  } else {
    ipYazdirildi = false; 
  }

  float t = dht.readTemperature();
  int sY = constrain(map(analogRead(SOIL_PIN), 3000, 1000, 0, 100), 0, 100);
  int lY = constrain(map(analogRead(LDR_PIN), 3400, 500, 0, 100), 0, 100);

  if (bakimTetiklendi && !bakimModuAktif) {
    bakimModuAktif = true;
    bakimTetiklendi = false;
    bakimBaslangicMs = millis();
    fanState = false; heatState = false; pumpState = false;
    // Bakımda tüm PWM çıkışlarını 0 yap
    ledcWrite(fanChannel, 0); ledcWrite(heatChannel, 0);
    ledcWrite(pumpChannel, 0); digitalWrite(PIN_MOR_LED, LOW);
    melodiBaslat();
  }

  // --- Otomasyon Mantığı (Histerezi + PWM) ---
  if (!bakimModuAktif) {
    // Fan Kontrolü
    if (t > TEMP_FAN_ON) fanState = true;
    else if (t < TEMP_FAN_OFF) fanState = false;
    
    // Isıtıcı Kontrolü
    if (t < TEMP_HEAT_ON) heatState = true;
    else if (t > TEMP_HEAT_OFF) heatState = false;

    // Pompa Kontrolü
    if (sY < SOIL_PUMP_ON) pumpState = true;
    else if (sY > SOIL_PUMP_OFF) pumpState = false;

    // Mor LED (Aydınlatma)
    if (lY < 30) digitalWrite(PIN_MOR_LED, HIGH); 
    else digitalWrite(PIN_MOR_LED, ledDurum);

    // Fiziksel PWM Çıkışlarını Güncelle
    ledcWrite(fanChannel, fanState ? FAN_POWER : 0);
    ledcWrite(heatChannel, heatState ? HEAT_POWER : 0); // Isıtıcı %50 (128) güçte çalışır
    ledcWrite(pumpChannel, pumpState ? PUMP_POWER : 0);
  }

  if (bakimModuAktif) {
    long kalan = 30 - ((millis() - bakimBaslangicMs) / 1000);
    if (kalan > 0) {
      if (millis() - ekranGuncellemeMs > 1000) {
        display.clearDisplay();
        display.setCursor(35, 0); display.setTextSize(1);
        display.println("BAKIMDA");
        display.setTextSize(4); display.setCursor(40, 25); 
        display.println(kalan);
        display.display();
        ekranGuncellemeMs = millis();
        if (kalan <= 3) tone(PIN_BUZZER, 2500, 100);
      }
    } else {
      bakimModuAktif = false;
      melodiBitir();
    }
  } 
  else {
    if (millis() - ekranGuncellemeMs > 5000) {
      display.clearDisplay();
      display.setCursor(0, 0); display.setTextSize(1);
      display.println("     YESIL ZIHIN");
      display.println("---------------------");
      display.printf("Toprak Nem : %%%d\n\n", sY);
      display.printf("Sicaklik   : %.1f C\n\n", t);
      display.printf("Isik Siddet: %%%d", lY);
      
      if (WiFi.status() != WL_CONNECTED) {
        display.setCursor(0, 56);
        display.print("WiFi: Baglaniyor...");
      }
      display.display();
      ekranGuncellemeMs = millis();
    }
  }

  if (WiFi.status() == WL_CONNECTED && !bakimModuAktif && (millis() - lastThingSpeak > 20000)) {
    ThingSpeak.setField(1, t);
    ThingSpeak.setField(2, sY);
    ThingSpeak.setField(3, lY);
    ThingSpeak.writeFields(myChannelNumber, myWriteAPIKey);
    lastThingSpeak = millis();
  }
}