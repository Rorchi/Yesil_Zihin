#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET   -1
#define SCREEN_ADDRESS 0x3C    // Çoğu 0.96" SSD1306 için

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Göz parametreleri (büyük gözler)
const int leftEyeX  = 40;
const int rightEyeX = 88;
const int eyeY      = 32;
const int eyeW      = 30;   // genişlik
const int eyeH      = 22;   // yükseklik
const int eyeR      = 6;    // köşe yuvarlatma

void drawAwakeFace() {
  display.clearDisplay();

  // SOL GÖZ
  display.fillRoundRect(
    leftEyeX - eyeW / 2,
    eyeY     - eyeH / 2,
    eyeW,
    eyeH,
    eyeR,
    SSD1306_WHITE
  );

  // SAĞ GÖZ
  display.fillRoundRect(
    rightEyeX - eyeW / 2,
    eyeY      - eyeH / 2,
    eyeW,
    eyeH,
    eyeR,
    SSD1306_WHITE
  );

  // HAFİF TEBESSÜM
  int cx = 64;      // ağız merkez X
  int cy = 47;      // 50'den 3 piksel yukarı alındı
  int r  = 14;      // yarıçap

  // Gerçek gülümseme ("U" şekli)
  float startAngle = 30.0 * PI / 180.0;
  float endAngle   = 150.0 * PI / 180.0;

  int prevX = cx + r * cos(startAngle);
  int prevY = cy + r * sin(startAngle);

  for (float a = startAngle; a <= endAngle; a += 0.06) {
    int x = cx + r * cos(a);
    int y = cy + r * sin(a);

    // Ana çizgi
    display.drawLine(prevX, prevY, x, y, SSD1306_WHITE);
    // +1 piksel kalınlık: hemen altına ikinci çizgi
    display.drawLine(prevX, prevY + 1, x, y + 1, SSD1306_WHITE);

    prevX = x;
    prevY = y;
  }

  display.display();
}



// Mutlu gözle neredeyse aynı, sadece üstten hafif çapraz kesik
void drawAngryEye(int cx, bool left) {
  // Mutlu gözle aynı boyutlar
  int x0 = cx - eyeW / 2;
  int y0 = eyeY - eyeH / 2;
  int w  = eyeW;
  int h  = eyeH;

  // Önce normal büyük yuvarlatılmış gözü çiz
  display.fillRoundRect(x0, y0, w, h, eyeR, SSD1306_WHITE);

  // Sonra üst kısmı hafif çapraz kesmek için siyah maske ekle
  if (left) {
    // Sol göz: dış taraf (sol) yukarıda, iç taraf (sağ) biraz daha aşağıda
    display.fillTriangle(
      x0,       y0,        // dış üst (yüksek)
      x0 + w,   y0,        // iç üst başlangıç
      x0 + w,   y0 + 6,    // iç tarafı 4 piksel aşağıya çek → hafif eğim
      SSD1306_BLACK
    );
  } else {
    // Sağ göz: simetri (dış taraf sağ, iç taraf sol)
    display.fillTriangle(
      x0 + w,   y0,        // dış üst
      x0,       y0,        // iç üst başlangıç
      x0,       y0 + 6,    // iç tarafı aşağı çek
      SSD1306_BLACK
    );
  }
}

void drawAngryFace() {
  display.clearDisplay();

  // Sol ve sağ sinirli göz
  drawAngryEye(leftEyeX,  true);
  drawAngryEye(rightEyeX, false);

  // Ağız yok, baloncuk yok, sadece gözlerle sinirli ifade
  display.display();
}


void setup() {
  Serial.begin(115200);
  delay(1000);

  // ESP32: SDA=21, SCL=22
  Wire.begin(21, 22);

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println("SSD1306 baslatilamadi, baglantilari kontrol et!");
    while (1) delay(1000);
  }

  display.clearDisplay();
  display.display();
}

void loop() {
  // 5 sn uyanık + tebessüm
  drawAwakeFace();
  delay(5000);

  // 5 sn uyuyor
  drawAngryFace();
  delay(5000);
}
