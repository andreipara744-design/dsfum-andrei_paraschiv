#include <LiquidCrystal.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

String buf = "";
int col = 0;

void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2);
  lcd.clear();
  lcd.print("Taste live:");
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\b' || c == 127) { // backspace
      if (buf.length() > 0) {
        buf.remove(buf.length() - 1);
        col = buf.length() % 16;
        int row = buf.length() / 16;
        if (row > 1) row = 1;
        lcd.setCursor(col, row > 0 ? 1 : 0);
        lcd.print(' ');
        lcd.setCursor(col, row > 0 ? 1 : 0);
      }
    } else if (c == '\n' || c == '\r') {
      // ignore sau clear
    } else if (c >= 32 && c < 127) {
      if (buf.length() < 32) {
        buf += c;
        int row = (buf.length() - 1) / 16;
        col = (buf.length() - 1) % 16;
        if (row > 1) {
          // shift up
          lcd.setCursor(0, 0);
          lcd.print(buf.substring(buf.length() - 32, buf.length() - 16));
          lcd.setCursor(0, 1);
          lcd.print(buf.substring(buf.length() - 16));
        } else {
          lcd.setCursor(col, row);
          lcd.print(c);
        }
      }
    }
  }
}
