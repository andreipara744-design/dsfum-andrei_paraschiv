#include <WiFi.h>
#include <HTTPClient.h>
#include <Adafruit_GFX.h>
#include "Arduino_ST7789.h"
#include <SPI.h>

#define TFT_MOSI 23
#define TFT_SCLK 18
#define TFT_DC   2
#define TFT_RST  4
#define TFT_CS   0

const char* ssid     = "Retea_WIFI";
const char* password = "Parola_retea_WIFI";

// Inlocuieste cu un URL care returneaza textul "RED" sau "GREEN"
// Exemplu: un fisier text pe un server, sau un endpoint simplu.
// Pentru test poti folosi un serviciu gen webhook.site sau un GitHub raw.
String serverUrl = "https://edu.info.uaic.ro/dezvoltarea-sistemelor-fizice-utilizand-microprocesoare/index.html";

Arduino_ST7789 tft = Arduino_ST7789(TFT_DC, TFT_RST, TFT_MOSI, TFT_SCLK, TFT_CS);
String lastColor = "";

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("Conectare la WiFi...");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }

  Serial.println("\nConectat!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  tft.init(240, 240);
  tft.setRotation(-1);
  tft.fillScreen(WHITE);
  tft.setCursor(30, 100);
  tft.setTextColor(BLACK);
  tft.setTextSize(2);
  tft.println("Astept valoare...");
}

void updateScreen(String color) {
  if (color == lastColor) return;
  lastColor = color;

  if (color == "RED") {
    tft.fillScreen(RED);
    tft.setCursor(70, 100);
    tft.setTextColor(WHITE);
    tft.setTextSize(3);
    tft.println("ROSU");
  } else if (color == "GREEN") {
    tft.fillScreen(GREEN);
    tft.setCursor(50, 100);
    tft.setTextColor(BLACK);
    tft.setTextSize(3);
    tft.println("VERDE");
  } else {
    tft.fillScreen(WHITE);
    tft.setCursor(20, 100);
    tft.setTextColor(BLACK);
    tft.setTextSize(2);
    tft.println("Valoare necunoscuta");
  }
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(serverUrl);
    int httpCode = http.GET();

    if (httpCode > 0) {
      String payload = http.getString();
      payload.toUpperCase();
      Serial.print("Raspuns: ");
      Serial.println(payload.substring(0, 50)); // doar inceputul

      // cautam in raspuns cuvantul cheie
      if (payload.indexOf("RED") >= 0 || payload.indexOf("ROSU") >= 0) {
        updateScreen("RED");
      } else if (payload.indexOf("GREEN") >= 0 || payload.indexOf("VERDE") >= 0) {
        updateScreen("GREEN");
      }
    } else {
      Serial.print("Eroare GET: ");
      Serial.println(httpCode);
    }
    http.end();
  }

  delay(5000);
}
