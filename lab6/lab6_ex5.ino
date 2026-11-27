#include <LiquidCrystal.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

#define btnRIGHT  0
#define btnUP     1
#define btnDOWN   2
#define btnLEFT   3
#define btnSELECT 4
#define btnNONE   5

int readButtons() {
  int v = analogRead(A0);
  if (v > 1000) return btnNONE;
  if (v < 50)   return btnRIGHT;
  if (v < 150)  return btnUP;
  if (v < 300)  return btnDOWN;
  if (v < 450)  return btnLEFT;
  if (v < 700)  return btnSELECT;
  return btnNONE;
}

// emoji personalizat - un smiley simplu
byte emoji[8] = {
  0b00000,
  0b01010,
  0b00000,
  0b00000,
  0b10001,
  0b01110,
  0b00000,
  0b00000
};

char charset[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.,!?-";
int charPos = 0;
String text = "";
int cursorCol = 0;
int lastBtn = btnNONE;

void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2);
  lcd.createChar(0, emoji);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Text:");
  lcd.setCursor(15, 0);
  lcd.print(charset[charPos]);
  lcd.setCursor(0, 1);
  lcd.print("SELECT=add L=send");
}

void loop() {
  int btn = readButtons();
  
  if (btn != lastBtn && btn != btnNONE) {
    delay(40);
    if (readButtons() == btn) {
      if (btn == btnUP) {
        charPos = (charPos + 1) % (sizeof(charset) - 1);
      }
      if (btn == btnDOWN) {
        charPos = (charPos - 1 + sizeof(charset) - 1) % (sizeof(charset) - 1);
      }
      if (btn == btnSELECT) {
        if (text.length() < 15) {
          text += charset[charPos];
          cursorCol = text.length();
        }
      }
      if (btn == btnLEFT) {
        // trimite textul
        Serial.println(text);
        lcd.setCursor(0, 1);
        lcd.print("Trimis!        ");
        delay(1000);
        text = "";
        cursorCol = 0;
      }
      if (btn == btnRIGHT) {
        // adauga emoji
        if (text.length() < 15) {
          text += (char)0; // placeholder, dar pe lcd e special
          // de fapt pentru text serial e greu, dar pe display:
        }
      }
      
      // refresh display
      lcd.setCursor(0, 0);
      lcd.print("                ");
      lcd.setCursor(0, 0);
      for (unsigned int i = 0; i < text.length(); i++) {
        if (text[i] == 0) lcd.write(byte(0));
        else lcd.print(text[i]);
      }
      lcd.setCursor(15, 0);
      if (charset[charPos] == ' ') lcd.print("_");
      else lcd.print(charset[charPos]);
      
      lcd.setCursor(0, 1);
      lcd.print("Len:");
      lcd.print(text.length());
      lcd.print(" SELECT=add  ");
    }
  }
  lastBtn = btn;
}
