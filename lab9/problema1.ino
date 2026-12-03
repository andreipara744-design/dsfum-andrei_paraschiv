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
            // final header - trimitem pagina in functie de path
            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/html");
            client.println();

            if (path.indexOf("/H") >= 0) {
              client.println("<!DOCTYPE html><html><body>");
              client.println("<h1>Stare: HIGH</h1>");
              client.println("<p><a href=\"/L\">Treci la LOW</a></p>");
              client.println("</body></html>");
            } else if (path.indexOf("/L") >= 0) {
              client.println("<!DOCTYPE html><html><body>");
              client.println("<h1>Stare: LOW</h1>");
              client.println("<p><a href=\"/H\">Treci la HIGH</a></p>");
              client.println("</body></html>");
            } else {
              client.println("<!DOCTYPE html><html><body>");
              client.println("<h1>Alege o stare</h1>");
              client.println("<p><a href=\"/H\">HIGH</a> | <a href=\"/L\">LOW</a></p>");
              client.println("</body></html>");
            }
            break;
          } else {
            // am o linie de request - o afisam si extragem path-ul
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
