#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>

// --- Wi-Fi Bilgileri ---
const char* ssid = "iPhone";
const char* pass = "Rt123456";

// --- Sensör Pinleri ---
#define DHTPIN 4
#define DHTTYPE DHT22
#define SOIL_PIN 34
#define LDR_PIN 35

DHT dht(DHTPIN, DHTTYPE);
WebServer server(80);

// Kalibrasyon Değerleri
const int SOIL_KURU = 3000, SOIL_ISLAK = 1000;
const int LDR_KARANLIK = 3400, LDR_AYDINLIK = 500;

// Web Sayfası İçeriği (HTML + CSS)
String getHTML() {
  float temp = dht.readTemperature();
  int soilHam = analogRead(SOIL_PIN);
  int ldrHam = analogRead(LDR_PIN);
  int soilYuzde = constrain(map(soilHam, SOIL_KURU, SOIL_ISLAK, 0, 100), 0, 100);
  int ldrYuzde = constrain(map(ldrHam, LDR_KARANLIK, LDR_AYDINLIK, 0, 100), 0, 100);

  String html = "<!DOCTYPE html><html lang='tr'><head><meta charset='UTF-8'>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<title>Yeşil Zihin</title>";
  html += "<style>";
  html += "body { font-family: Arial, sans-serif; background-color: #f4f4f4; display: flex; flex-direction: column; align-items: center; padding: 20px; }";
  html += ".header { background-color: #82E061; color: white; padding: 15px 60px; border-radius: 30px; font-weight: bold; font-size: 24px; margin-bottom: 30px; box-shadow: 0 4px 6px rgba(0,0,0,0.1); }";
  html += ".card { background-color: #BDBFC1; width: 300px; padding: 20px; border-radius: 20px; margin-bottom: 20px; font-size: 18px; color: #333; box-shadow: 0 4px 6px rgba(0,0,0,0.1); }";
  html += ".label { font-weight: bold; margin-bottom: 5px; }";
  html += "img { width: 150px; margin-top: 20px; }";
  html += "</style>";
  // Sayfanın her 5 saniyede bir kendini yenilemesi için:
  html += "<script>setTimeout(function(){ location.reload(); }, 5000);</script>";
  html += "</head><body>";
  
  html += "<div class='header'>YEŞİL ZİHİN</div>";
  
  html += "<div class='card'><div class='label'>Toprak Nem Orani:</div> %" + String(soilYuzde) + "</div>";
  html += "<div class='card'><div class='label'>Isik Şiddeti:</div> %" + String(ldrYuzde) + "</div>";
  html += "<div class='card'><div class='label'>Sicaklik:</div> " + String(temp, 1) + " °C</div>";
  
  // Bitki görseli yerine emoji veya bir placeholder kullanabilirsin
  html += "<div style='font-size: 80px;'>🌿</div>"; 
  html += "<p style='color: #888; font-weight: bold;'>Herbs</p>";

  html += "</body></html>";
  return html;
}

void handleRoot() {
  server.send(200, "text/html", getHTML());
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  
  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  
  Serial.println("");
  Serial.print("Bağlandı! IP Adresi: ");
  Serial.println(WiFi.localIP()); 

  server.on("/", handleRoot);
  server.begin();
}

void loop() {
  server.handleClient();
}