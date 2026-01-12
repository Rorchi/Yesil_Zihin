#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include "ThingSpeak.h"

// --- Wi-Fi ve ThingSpeak Ayarları ---
const char* ssid = "iPhone";
const char* pass = "Rt123456";
unsigned long myChannelNumber = 1; 
const char * myWriteAPIKey = "KECXSJYDH2UPO4H6";

// --- Pin Tanımlamaları ---
#define DHTPIN 4
#define DHTTYPE DHT22
#define SOIL_PIN 34
#define LDR_PIN 35
#define PIN_MOR_LED 26 // Mor LED'in bağlı olduğu MOSFET pini

// --- Objeler ve Durumlar ---
DHT dht(DHTPIN, DHTTYPE);
WebServer server(80);
WiFiClient client;
Adafruit_SSD1306 display(128, 64, &Wire, -1);

bool ledDurum = false; // LED'in anlık durumu

// Kalibrasyon
const int SOIL_KURU = 3000, SOIL_ISLAK = 1000;
const int LDR_KARANLIK = 3400, LDR_AYDINLIK = 500;
unsigned long lastThingSpeak = 0;

// --- Web Arayüzü (Görsel Tasarımlı) ---
String getHTML() {
  float t = dht.readTemperature();
  int sH = analogRead(SOIL_PIN);
  int lH = analogRead(LDR_PIN);
  int sY = constrain(map(sH, SOIL_KURU, SOIL_ISLAK, 0, 100), 0, 100);
  int lY = constrain(map(lH, LDR_KARANLIK, LDR_AYDINLIK, 0, 100), 0, 100);

  String ptr = "<!DOCTYPE html><html><head><meta charset='UTF-8' name='viewport' content='width=device-width, initial-scale=1.0'>";
  ptr += "<title>Yeşil Zihin</title><style>";
  ptr += "body { font-family: Arial; background: #f4f4f4; display: flex; flex-direction: column; align-items: center; }";
  ptr += ".header { background: #82E061; color: white; padding: 15px 50px; border-radius: 30px; font-size: 24px; margin: 20px; }";
  ptr += ".card { background: #BDBFC1; width: 280px; padding: 20px; border-radius: 15px; margin: 10px; font-size: 18px; box-shadow: 0 4px 6px rgba(0,0,0,0.1); }";
  // Mor Buton Tasarımı
  ptr += ".btn-mor { background-color: #8E44AD; color: white; padding: 15px 40px; border-radius: 10px; border: none; font-size: 18px; font-weight: bold; cursor: pointer; text-decoration: none; margin-bottom: 20px; }";
  ptr += "img { width: 120px; margin-top: 20px; }";
  ptr += "</style></head><body>";
  
  ptr += "<div class='header'>YEŞİL ZİHİN</div>";

  // LED Butonu (Bitkinin hemen üstünde)
  ptr += "<a href='/toggleLED' class='btn-mor'>LED: " + String(ledDurum ? "Açık" : "Kapalı") + "</a>";

  ptr += "<div class='card'><b>Toprak Nem Oranı:</b> %" + String(sY) + "</div>";
  ptr += "<div class='card'><b>Işık Şiddeti:</b> %" + String(lY) + "</div>";
  ptr += "<div class='card'><b>Sıcaklık:</b> " + String(t, 1) + " °C</div>";
  
  ptr += "<img src='https://cdn-icons-png.flaticon.com/512/628/628283.png'>";
  ptr += "<p style='color:#888'>Herbs</p>";
  
  // Verilerin güncel kalması için otomatik yenileme (Butona basılmadığında)
  ptr += "<script>setTimeout(function(){ location.reload(); }, 10000);</script>";
  ptr += "</body></html>";
  return ptr;
}

// Butona tıklandığında çalışacak fonksiyon
void handleToggleLED() {
  ledDurum = !ledDurum; // Durumu tersine çevir
  digitalWrite(PIN_MOR_LED, ledDurum ? HIGH : LOW);
  server.sendHeader("Location", "/"); // Tekrar ana sayfaya yönlendir
  server.send(303);
}

void handleRoot() { server.send(200, "text/html", getHTML()); }

void setup() {
  Serial.begin(115200);
  pinMode(PIN_MOR_LED, OUTPUT);
  digitalWrite(PIN_MOR_LED, LOW);
  dht.begin();
  
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { for(;;); }
  display.clearDisplay();

  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  
  Serial.println("\nIP: " + WiFi.localIP().toString());
  
  ThingSpeak.begin(client);
  
  // Web rotaları
  server.on("/", handleRoot);
  server.on("/toggleLED", handleToggleLED); 
  server.begin();
}

void loop() {
  server.handleClient();

  float temp = dht.readTemperature();
  int sH = analogRead(SOIL_PIN);
  int lH = analogRead(LDR_PIN);
  int sY = constrain(map(sH, SOIL_KURU, SOIL_ISLAK, 0, 100), 0, 100);
  int lY = constrain(map(lH, LDR_KARANLIK, LDR_AYDINLIK, 0, 100), 0, 100);

  // OLED Güncelleme
  display.clearDisplay();
  display.setCursor(0, 0); // En üstten başla
  display.setTextSize(1);
  display.setTextColor(WHITE);
  
  display.println("   YESIL ZIHIN"); // Başlığı ortalamaya çalışalım
  display.println("---------------------");
  display.println(""); // Bir satır boşluk

  // Verileri alt alta yazdırıyoruz
  display.print("Toprak Nem: %");
  display.println(sY);
  display.println(""); // Satır arası boşluk

  display.print("Sicaklik  : ");
  if (isnan(temp)) display.println("Hata!");
  else {
    display.print(temp, 1);
    display.println(" C");
  }
  display.println(""); // Satır arası boşluk

  display.print("Isik Siddet: %");
  display.println(lY);

  display.display(); // Ekrana gönder

  // ThingSpeak (20 sn)
  if (millis() - lastThingSpeak > 20000) {
    ThingSpeak.setField(1, sY);
    ThingSpeak.setField(2, temp);
    ThingSpeak.setField(3, lY);
    ThingSpeak.writeFields(myChannelNumber, myWriteAPIKey);
    lastThingSpeak = millis();
  }
}