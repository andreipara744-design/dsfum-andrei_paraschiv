#include <WiFi.h>
#include <WiFiAP.h>
#include <Adafruit_GFX.h>
#include "Arduino_ST7789.h"
#include <SPI.h>

#define TFT_MOSI 23
#define TFT_SCLK 18
#define TFT_DC   2
#define TFT_RST  4
#define TFT_CS   0

const char *ssid = "Arduino-ESP32";
const char *password = "dsfum-esp32";

WiFiServer server(80);
Arduino_ST7789 tft = Arduino_ST7789(TFT_DC, TFT_RST, TFT_MOSI, TFT_SCLK, TFT_CS);

char line[256];
int idx = 0;

void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("Configuring access point...");

  if (!WiFi.softAP(ssid, password)) {
    Serial.println("Soft AP failed.");
    while (1);
  }

  IPAddress myIP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(myIP);
  server.begin();
  Serial.println("Server started");

  tft.init(240, 240);
  tft.setRotation(-1);
  tft.fillScreen(WHITE);
  tft.setTextWrap(true);
  tft.setCursor(20, 100);
  tft.setTextColor(BLACK);
  tft.setTextSize(2);
  tft.println("Astept comanda");
}

void loop() {
  WiFiClient client = server.available();
  if (client) {
    Serial.println("Client conectat");
    memset(line, 0, 256);
    idx = 0;
    String path = "";

    while (client.connected()) {
      if (client.available()) {
        char c = client.read();
        if (c == '\n') {
          if (strlen(line) == 0) {
            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/html");
            client.println();
            client.println("<!DOCTYPE html><html><head>");
            client.println("<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">");
            client.println("<style>body{text-align:center;font-family:sans-serif;}");
            client.println("a{display:inline-block;padding:20px 40px;margin:15px;font-size:1.4em;");
            client.println("text-decoration:none;border-radius:10px;color:white;}");
            client.println(".red{background:#e74c3c;}.green{background:#27ae60;}</style>");
            client.println("</head><body>");
            client.println("<h1>Controleaza ecranul</h1>");
            client.println("<a class=\"red\" href=\"/R\">ROSU</a>");
            client.println("<a class=\"green\" href=\"/G\">VERDE</a>");
            client.println("</body></html>");
            break;
          } else {
            Serial.println(line);
            if (strstr(line, "GET ")) path = String(line);

            if (path.indexOf("GET /R") >= 0) {
              tft.fillScreen(RED);
              tft.setCursor(70, 100);
              tft.setTextColor(WHITE);
              tft.setTextSize(3);
              tft.println("ROSU");
            } else if (path.indexOf("GET /G") >= 0) {
              tft.fillScreen(GREEN);
              tft.setCursor(60, 100);
              tft.setTextColor(BLACK);
              tft.setTextSize(3);
              tft.println("VERDE");
            }

            memset(line, 0, 256);
            idx = 0;
          }
        } else if (c != '\r') {
          if (idx < 255) line[idx++] = c;
        }
      }
    }
    delay(1);
    client.stop();
    Serial.println("Client deconectat");
  }
}
