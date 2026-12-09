#include <Arduino.h>
#include <WiFi.h>
#include <TFT_eSPI.h>
#include <Arduino_GFX_Library.h>
#include "MyRobot61A.h"
#include "MyRobot61B.h"
#include "MyRobot61C.h"
#include "secrets.h"   // WiFi / API / MQTT credentials (not in Git - see secrets.example.h)

// ---------------- WiFi ----------------
const char* ssid     = SECRET_WIFI_SSID;
const char* password = SECRET_WIFI_PASSWORD;

// ==== מסך B - HSPI ====
#define TFT_CS_B   16
#define TFT_DC_B   17
#define TFT_RST_B  15
#define TFT_SCK_B  14
#define TFT_MOSI_B 13

// ==== מסך C - GC9A01 עגול (שיתוף VSPI עם מסך A) ====
#define TFT_CS_C   25
#define TFT_DC_C   26
#define TFT_RST_C  27

// ===================== מסך A =====================
TFT_eSPI tftA = TFT_eSPI();

// ===================== מסך B =====================
Arduino_DataBus *busB = new Arduino_ESP32SPI(TFT_DC_B, TFT_CS_B, TFT_SCK_B, TFT_MOSI_B, -1, HSPI, false);
Arduino_GFX *gfxB = new Arduino_ILI9488_18bit(busB, TFT_RST_B, 1, false);

// ===================== מסך C (GC9A01 עגול) =====================
// שיתוף VSPI עם מסך A (MOSI=23, SCLK=18) - CS שונה!
Arduino_DataBus *busC = new Arduino_ESP32SPI(TFT_DC_C, TFT_CS_C, 18, 23, -1, VSPI, false);
Arduino_GFX *gfxC = new Arduino_GC9A01(busC, TFT_RST_C, 0, true);

// ================== יצירת מחלקות ==================
MyRobot61A displayA(&tftA);
MyRobot61B displayB(gfxB);
MyRobot61C displayC(gfxC);

MyRobot61B* gDisplayB = &displayB;

// ================== טיימרים ==================
unsigned long lastUpdateB = 0;
unsigned long lastUpdateC = 0;

void setup() {
  Serial.begin(115200);
  delay(200);

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(200);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");

  // אתחול מסכים
  displayA.init();
  displayB.init();
  displayC.init(); // ✅ מסך פרצוף

  displayA.setDisplayB(&displayB);

  // תזכורות דוגמה
  displayB.setReminder("Buy milk");
  displayB.setReminder("Meeting 14:00");

  Serial.println("Setup complete!");
}

void loop() {
  // מסך A - תמיד רץ
  displayA.loop();

  // מסך B - כל שנייה
  if (millis() - lastUpdateB >= 1000) {
    lastUpdateB = millis();
    displayB.update();
  }

  // מסך C - עדכון אנימציה (מצמוץ)
  if (millis() - lastUpdateC >= 35) {
    lastUpdateC = millis();
    displayC.update();
  }

  delay(5);
}