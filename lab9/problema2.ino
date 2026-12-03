#include <WiFi.h>

const char* ssid     = "Retea WIFi";
const char* password = "Parola retea WiFi";

WiFiServer server(80);
char line[256];
int idx = 0;

void setup() {
  Serial.begin(115200);
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("WiFi connected. IP: ");
  Serial.println(WiFi.localIP());
  server.begin();
}

void loop() {
  WiFiClient client = server.available();
  if (client) {
    Serial.println("Client nou.");
    memset(line, 0, 256);
    idx = 0;
    String path = "";

    while (client.connected()) {
      if (client.available()) {
        char c = client.read();
        if (c == '\n') {
          if (strlen(line) == 0) {
            // final header
            if (path.indexOf("style.css") >= 0) {
              // trimitem CSS
              client.println("HTTP/1.1 200 OK");
              client.println("Content-type:text/css");
              client.println();
              client.println("body { font-family: Arial, sans-serif; text-align: center; background: #f0f0f0; }");
              client.println("h1 { color: #333; }");
              client.println(".btn { display: inline-block; padding: 12px 24px; margin: 10px; ");
              client.println("background: #4CAF50; color: white; text-decoration: none; border-radius: 6px; }");
              client.println(".btn:hover { background: #45a049; }");
              client.println(".high { color: red; font-size: 2em; }");
              client.println(".low { color: blue; font-size: 2em; }");
            } else {
              client.println("HTTP/1.1 200 OK");
              client.println("Content-type:text/html");
              client.println();
              client.println("<!DOCTYPE html><html><head>");
              client.println("<link rel=\"stylesheet\" href=\"/style.css\">");
              client.println("</head><body>");

              if (path.indexOf("/H") >= 0) {
                client.println("<h1 class=\"high\">Stare: HIGH</h1>");
                client.println("<a class=\"btn\" href=\"/L\">Treci la LOW</a>");
              } else if (path.indexOf("/L") >= 0) {
                client.println("<h1 class=\"low\">Stare: LOW</h1>");
                client.println("<a class=\"btn\" href=\"/H\">Treci la HIGH</a>");
              } else {
                client.println("<h1>Alege o stare</h1>");
                client.println("<a class=\"btn\" href=\"/H\">HIGH</a>");
                client.println("<a class=\"btn\" href=\"/L\">LOW</a>");
              }
              client.println("</body></html>");
            }
            break;
          } else {
            Serial.print("URL accesat: ");
            Serial.println(line);
            if (strstr(line, "GET ")) {
              path = String(line);
            }
            memset(line, 0, 256);
            idx = 0;
          }
        } else if (c != '\r') {
          if (idx < 255) line[idx++] = c;
        }
      }
    }
    client.stop();
    Serial.println("Client deconectat.");
  }
}
