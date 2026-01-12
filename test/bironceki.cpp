#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include "ThingSpeak.h"

// --- Ayarlar ---
const char* ssid = "iPhone";
const char* pass = "Rt123456";
unsigned long myChannelNumber = 1; 
const char * myWriteAPIKey = "DRLUSWILOVJI2NGT";

// --- Pin Tanımlamaları ---
#define PIN_MOR_LED 26
#define PIN_FAN     27
#define PIN_ISITICI 32
#define PIN_POMPA   25
#define PIN_BUZZER  13
#define PIN_BUTON   33  // Bakım modu için kesme butonu
#define DHTPIN      4
#define SOIL_PIN    34
#define LDR_PIN     35

// --- PWM Ayarları ---
const int pwmFreq = 5000;
const int pwmResolution = 8;
const int fanChannel = 0;
const int heatChannel = 1;
const int pumpChannel = 2;

// --- GÜÇ AYARLARI (0-255) ---
const int HEAT_POWER = 128; // %50 GÜÇ
const int FAN_POWER = 255;  
const int PUMP_POWER = 128; 

// --- Histerezi Eşik Değerleri ---
const float TEMP_FAN_ON = 25.5;    
const float TEMP_FAN_OFF = 20.5;   
const float TEMP_HEAT_ON = 18.0;   
const float TEMP_HEAT_OFF = 20.0;  
const int   SOIL_PUMP_ON = 40;     
const int   SOIL_PUMP_OFF = 55;    

DHT dht(DHTPIN, DHT22);
WebServer server(80);
WiFiClient client;
Adafruit_SSD1306 display(128, 64, &Wire, -1);

bool ledDurum = false;
bool fanManuelDurum = false; 
unsigned long ekranGuncellemeMs = 0;
unsigned long lastThingSpeak = 0;
bool ipYazdirildi = false;

bool fanState = false;
bool heatState = false;
bool pumpState = false;

// --- Bakım Modu Değişkenleri ---
volatile bool bakimModu = false;
unsigned long bakimBaslangicMs = 0;
const unsigned long bakimSuresi = 30000; // 30 saniye

// Kesme fonksiyonu (Butona basıldığında çalışır)
void IRAM_ATTR handleMaintenance() {
  if (!bakimModu) {
    bakimModu = true;
    bakimBaslangicMs = millis();
  }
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
  html += ".btn-mor { display: block; width: 220px; background-color: #8E44AD; color: white; padding: 15px; border-radius: 15px; text-decoration: none; font-weight: bold; margin-bottom: 10px; font-size: 18px; text-align: center; box-shadow: 0 4px 6px rgba(0,0,0,0.2); }";
  html += ".btn-mavi { display: block; width: 220px; background-color: #87CEEB; color: #333; padding: 15px; border-radius: 15px; text-decoration: none; font-weight: bold; margin-bottom: 20px; font-size: 18px; text-align: center; box-shadow: 0 4px 6px rgba(0,0,0,0.2); }";
  html += "</style></head><body>";
  
  if(bakimModu) {
    html += "<div class='header' style='background-color: #E74C3C;'>SISTEM BAKIMDA</div>";
    html += "<p>Lütfen 30 saniye bekleyiniz...</p>";
  } else {
    html += "<div class='header'>YEŞİL ZİHİN</div>";
    html += "<a href='/toggle' class='btn-mor'>MOR LED: " + String(ledDurum ? "KAPAT" : "AÇ") + "</a>";
    html += "<a href='/toggleFan' class='btn-mavi'>FAN: " + String(fanManuelDurum ? "DURDUR" : "ÇALIŞTIR") + "</a>";
    html += "<div class='card'><div class='label'>Toprak Nem Orani:</div> %" + String(soilYuzde) + "</div>";
    html += "<div class='card'><div class='label'>Isik Şiddeti:</div> %" + String(ldrYuzde) + "</div>";
    html += "<div class='card'><div class='label'>Sicaklik:</div> " + String(temp, 1) + " °C</div>";
  }
  html += "<div style='font-size: 80px;'>🥬</div><p style='color: #888; font-weight: bold;'>Marul8</p></body></html>";
  return html;
}

void setup() {
  Serial.begin(115200);
  
  ledcSetup(fanChannel, pwmFreq, pwmResolution);
  ledcAttachPin(PIN_FAN, fanChannel);
  ledcWrite(fanChannel, 0);

  ledcSetup(heatChannel, pwmFreq, pwmResolution);
  ledcAttachPin(PIN_ISITICI, heatChannel);
  ledcWrite(heatChannel, 0);

  ledcSetup(pumpChannel, pwmFreq, pwmResolution);
  ledcAttachPin(PIN_POMPA, pumpChannel);
  ledcWrite(pumpChannel, 0);

  pinMode(PIN_MOR_LED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  
  // Bakım butonu ayarı (Kesme eklendi)
  pinMode(PIN_BUTON, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_BUTON), handleMaintenance, FALLING);

  delay(1500); 

  dht.begin();
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) Serial.println("OLED Hatasi!");
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.display();

  WiFi.begin(ssid, pass); 
  ThingSpeak.begin(client);
  
  server.on("/", []() { server.send(200, "text/html", getHTML()); });
  server.on("/toggle", []() {
    if(!bakimModu) {
      ledDurum = !ledDurum; 
      digitalWrite(PIN_MOR_LED, ledDurum ? HIGH : LOW);
    }
    server.sendHeader("Location", "/"); server.send(303);
  });
  server.on("/toggleFan", []() {
    if(!bakimModu) fanManuelDurum = !fanManuelDurum;
    server.sendHeader("Location", "/"); server.send(303);
  });
  server.begin();
  
  melodiBitir(); 
}

void loop() {
  // --- BAKIM MODU MANTIĞI ---
  if (bakimModu) {
    unsigned long gecenSure = millis() - bakimBaslangicMs;
    int kalanSaniye = 30 - (gecenSure / 1000);

    // Tüm çıkışları kapat
    ledcWrite(fanChannel, 0);
    ledcWrite(heatChannel, 0);
    ledcWrite(pumpChannel, 0);
    digitalWrite(PIN_MOR_LED, LOW);
    
    // OLED Ekran Bakım Görüntüsü
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(20, 10);
    display.println("BAKIM BASLADI");
    display.setTextSize(3);
    display.setCursor(45, 30);
    display.printf("%d", kalanSaniye);
    display.display();

    if (gecenSure >= bakimSuresi) {
      display.clearDisplay();
      display.setTextSize(1);
      display.setCursor(25, 25);
      display.println("BAKIM BITTI");
      display.display();
      delay(2000);
      bakimModu = false; // Bakımdan çık
    }
    
    if (WiFi.status() == WL_CONNECTED) server.handleClient();
    return; // Bakım modundayken loop'un geri kalanını çalıştırma
  }

  // --- NORMAL ÇALIŞMA MODU ---
  if (WiFi.status() == WL_CONNECTED) {
    server.handleClient();
  }

  float t = dht.readTemperature();
  int sY = constrain(map(analogRead(SOIL_PIN), 3000, 1000, 0, 100), 0, 100);
  int lY = constrain(map(analogRead(LDR_PIN), 3400, 500, 0, 100), 0, 100);

  if (millis() > 5000) {
    if (fanManuelDurum) fanState = true;
    else {
      if (t > TEMP_FAN_ON) fanState = true;
      else if (t < TEMP_FAN_OFF) fanState = false;
    }
    
    if (t < TEMP_HEAT_ON) heatState = true; else if (t > TEMP_HEAT_OFF) heatState = false;
    if (sY < SOIL_PUMP_ON) pumpState = true; else if (sY > SOIL_PUMP_OFF) pumpState = false;
    if (lY < 30) digitalWrite(PIN_MOR_LED, HIGH); else digitalWrite(PIN_MOR_LED, ledDurum);

    ledcWrite(fanChannel, fanState ? FAN_POWER : 0);
    ledcWrite(heatChannel, heatState ? HEAT_POWER : 0);
    ledcWrite(pumpChannel, pumpState ? PUMP_POWER : 0);
  }

  if (millis() - ekranGuncellemeMs > 5000) {
      display.clearDisplay(); display.setCursor(0, 0); display.setTextSize(1);
      display.println("     YESIL ZIHIN"); display.println("---------------------");
      display.printf("Toprak Nem : %%%d\n\n", sY); display.printf("Sicaklik   : %.1f C\n\n", t);
      display.printf("Isik Siddet: %%%d", lY);
      if (WiFi.status() != WL_CONNECTED) { display.setCursor(0, 56); display.print("WiFi: Araniyor..."); }
      display.display(); ekranGuncellemeMs = millis();
  }

  if (WiFi.status() == WL_CONNECTED && (millis() - lastThingSpeak > 20000)) {
    ThingSpeak.setField(1, t); ThingSpeak.setField(2, sY); ThingSpeak.setField(3, lY);
    ThingSpeak.writeFields(myChannelNumber, myWriteAPIKey); lastThingSpeak = millis();
  }
}