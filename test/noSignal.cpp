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
const char * myWriteAPIKey = "KECXSJYDH2UPO4H6";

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

// --- Durum Değişkenleri ---
volatile bool bakimTetiklendi = false;
bool bakimModuAktif = false;
unsigned long bakimBaslangicMs = 0;
unsigned long sonBasmaZamani = 0;
unsigned long ekranGuncellemeMs = 0;
unsigned long lastThingSpeak = 0;
bool ipYazdirildi = false;

const int SOIL_KURU = 3000, SOIL_ISLAK = 1000;
const int LDR_KARANLIK = 3400, LDR_AYDINLIK = 500;

void IRAM_ATTR bakimKesmesi() {
  unsigned long suAn = millis();
  if (suAn - sonBasmaZamani > 1000) { 
    bakimTetiklendi = true;
    sonBasmaZamani = suAn;
  }
}

// Web Arayüzü (getHTML içeriği buraya gelecek)
String getHTML() {
  return "<html><body><h1>Yesil Zihin Web Sunucusu Aktif</h1></body></html>";
}

void setup() {
  Serial.begin(115200);
  delay(1000); 
  Serial.println("\n--- SISTEM BASLATILIYOR ---");

  pinMode(PIN_MOR_LED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(BUTON_KESME, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BUTON_KESME), bakimKesmesi, FALLING);

  dht.begin();
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) Serial.println("OLED Hatasi!");
  
  display.clearDisplay();
  display.display();

  // WiFi başlatılıyor
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, pass);
  Serial.print("WiFi Baglantisi Bekleniyor: ");
  Serial.println(ssid);

  ThingSpeak.begin(client);
  server.on("/", []() { server.send(200, "text/html", getHTML()); });
  server.begin();
}

void loop() {
  // --- WIFI DURUM VE SERI MONITOR TAKIBI ---
  if (WiFi.status() == WL_CONNECTED) {
    if (!ipYazdirildi) {
      Serial.print("\n>>> BAGLANTI SAGLANDI! IP ADRESI: ");
      Serial.println(WiFi.localIP());
      ipYazdirildi = true;
    }
    server.handleClient();
  } else {
    if (ipYazdirildi) {
      Serial.println("\n>>> BAGLANTI KOPARILDI!");
      ipYazdirildi = false;
    }
    // Baglanamıyorsa seri monitöre her 3 saniyede bir durum yaz
    static unsigned long sonLog = 0;
    if(millis() - sonLog > 3000) {
      Serial.println("WiFi aranıyor: " + String(ssid) + " ...");
      sonLog = millis();
    }
  }

  // Bakım Modu Tetikleme
  if (bakimTetiklendi && !bakimModuAktif) {
    bakimModuAktif = true;
    bakimTetiklendi = false;
    bakimBaslangicMs = millis();
    digitalWrite(PIN_MOR_LED, LOW);
  }

  // --- EKRAN GUNCELLEME (Saniyede 1 kez) ---
  if (millis() - ekranGuncellemeMs > 1000) {
    display.clearDisplay();
    display.setTextColor(WHITE);
    display.setTextSize(1);

    if (bakimModuAktif) {
      long kalan = 30 - ((millis() - bakimBaslangicMs) / 1000);
      if (kalan > 0) {
        display.setCursor(25, 0); display.println("BAKIM MODU");
        display.setCursor(45, 25); display.setTextSize(4); display.println(kalan);
        if (kalan <= 5) { digitalWrite(PIN_BUZZER, HIGH); delay(20); digitalWrite(PIN_BUZZER, LOW); }
      } else {
        bakimModuAktif = false;
        digitalWrite(PIN_BUZZER, HIGH); delay(500); digitalWrite(PIN_BUZZER, LOW);
      }
    } 
    else {
      // NORMAL VERI AKISI
      float t = dht.readTemperature();
      int sY = constrain(map(analogRead(SOIL_PIN), SOIL_KURU, SOIL_ISLAK, 0, 100), 0, 100);
      int lY = constrain(map(analogRead(LDR_PIN), LDR_KARANLIK, LDR_AYDINLIK, 0, 100), 0, 100);

      display.setCursor(0, 0);
      display.println("   YESIL ZIHIN");
      display.println("---------------------");
      display.printf("Toprak Nem : %%%d\n\n", sY);
      display.printf("Sicaklik   : %.1f C\n\n", t);
      display.printf("Isik Siddet: %%%d", lY);
      
      // --- INTERNET YOKSA EN ALT SATIRA UYARI ---
      if (WiFi.status() != WL_CONNECTED) {
        display.setCursor(20, 56); 
        display.println("NO WIFI SIGNAL");
      }
    }

    display.display();
    ekranGuncellemeMs = millis();
  }

  // ThingSpeak
  if (WiFi.status() == WL_CONNECTED && !bakimModuAktif && (millis() - lastThingSpeak > 20000)) {
    ThingSpeak.setField(1, constrain(map(analogRead(SOIL_PIN), SOIL_KURU, SOIL_ISLAK, 0, 100), 0, 100));
    ThingSpeak.writeFields(myChannelNumber, myWriteAPIKey);
    lastThingSpeak = millis();
  }
}