#include <LiquidCrystal.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

String message = "";
int lineStart = 0;
unsigned long lastChange = 0;
const unsigned long pauseMs = 3000;
bool hasMsg = false;

void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2);
  lcd.clear();
  lcd.print("Trimite mesaj");
  Serial.println("Trimite un mesaj lung (50-500 chars)");
}

void loop() {
  if (Serial.available()) {
    message = Serial.readStringUntil('\n');
    message.trim();
    if (message.length() > 0) {
      hasMsg = true;
      lineStart = 0;
      lastChange = millis();
      lcd.clear();
    }
  }

  if (!hasMsg) return;

  if (millis() - lastChange >= pauseMs) {
    lastChange = millis();
    
    // calculam cate linii de 16 caractere
    int totalLines = (message.length() + 15) / 16;
    
    String line1 = "";
    String line2 = "";
    
    // linia de sus = linia anterioara de jos
    // linia de jos = urmatoarea
    int idx = lineStart * 16;
    if (idx < (int)message.length()) {
      line2 = message.substring(idx, min(idx + 16, (int)message.length()));
    }
    
    if (lineStart > 0) {
      int prev = (lineStart - 1) * 16;
      line1 = message.substring(prev, min(prev + 16, (int)message.length()));
    }
    
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(line1);
    lcd.setCursor(0, 1);
    lcd.print(line2);
    
    lineStart++;
    if (lineStart > totalLines) {
      lineStart = 0; // reia
    }
  }
}
