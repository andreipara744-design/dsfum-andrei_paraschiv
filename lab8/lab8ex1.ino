#include <Adafruit_GFX.h>
#include "Arduino_ST7789.h"
#include <SPI.h>
#include <WiFi.h>

#define TFT_MOSI 23
#define TFT_SCLK 18
#define TFT_DC   2
#define TFT_RST  4
#define TFT_CS   0

Arduino_ST7789 tft = Arduino_ST7789(TFT_DC, TFT_RST, TFT_MOSI, TFT_SCLK, TFT_CS);

void setup() {
  Serial.begin(115200);
  delay(200);

  // init ecran
  tft.init(240, 240);
  tft.setRotation(-1);
  tft.fillScreen(BLACK);
  tft.setTextWrap(true);
  tft.setTextSize(2);

  // wifi in station mode, doar scan
  WiFi.mode(WIFI_MODE_STA);
  WiFi.disconnect();
  delay(100);

  tft.setCursor(10, 20);
  tft.setTextColor(WHITE);
  tft.println("Scanare WiFi...");
}

void loop() {
  int n = WiFi.scanNetworks();

  if (n == 0) {
    tft.fillScreen(BLACK);
    tft.setCursor(10, 80);
    tft.setTextColor(RED);
    tft.println("Nicio retea");
    Serial.println("Nu s-au gasit retele.");
  } else {
    // cautam RSSI-ul cel mai mare
    int bestIndex = 0;
    int bestRSSI = WiFi.RSSI(0);

    for (int i = 1; i < n; i++) {
      if (WiFi.RSSI(i) > bestRSSI) {
        bestRSSI = WiFi.RSSI(i);
        bestIndex = i;
      }
    }

    String strongestSSID = WiFi.SSID(bestIndex);

    // afisare pe ecran
    tft.fillScreen(BLACK);
    tft.setCursor(10, 40);
    tft.setTextColor(GREEN);
    tft.println("Cea mai puternica:");
    
    tft.setCursor(10, 90);
    tft.setTextColor(WHITE);
    tft.setTextSize(2);
    tft.println(strongestSSID);

    tft.setCursor(10, 140);
    tft.setTextColor(YELLOW);
    tft.print("RSSI: ");
    tft.print(bestRSSI);
    tft.println(" dBm");

    // si pe serial
    Serial.printf("Cea mai puternica: %s (%d dBm)\n", 
                  strongestSSID.c_str(), bestRSSI);
  }

  delay(10000); // rescan la 10 secunde
}
