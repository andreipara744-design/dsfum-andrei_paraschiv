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

String text = "";
int line = 0;
int offset = 0;
unsigned long lastScroll = 0;
int delayMs = 250;
bool running = false;

void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2);
  lcd.clear();
  lcd.print("Astept input...");
  Serial.println("Trimite: <linie> <text>");
  Serial.println("Exemplu: 0 Salut lume");
}

void loop() {
  if (Serial.available()) {
    String input = Serial.readStringUntil('\n');
    input.trim();
    if (input.length() > 2) {
      int sp = input.indexOf(' ');
      if (sp > 0) {
        line = constrain(input.substring(0, sp).toInt(), 0, 1);
        text = input.substring(sp + 1);
        offset = 0;
        running = true;
        lcd.clear();
        lastScroll = millis();
      }
    }
  }

  int btn = readButtons();
  static int lastBtn = btnNONE;
  if (btn != lastBtn) {
    if (btn == btnUP && delayMs > 80) delayMs -= 40;
    if (btn == btnDOWN && delayMs < 800) delayMs += 40;
    lastBtn = btn;
  }

  if (!running || text.length() == 0) return;

  if (millis() - lastScroll >= (unsigned long)delayMs) {
    lastScroll = millis();
    
    // construim string-ul de 16 caractere cu padding
    String padded = text + "                "; // spatii la final ca sa iasa curat
    int total = padded.length();
    
    lcd.setCursor(0, line);
    for (int i = 0; i < 16; i++) {
      int idx = (offset + i) % total;
      lcd.print(padded.charAt(idx));
    }
    
    offset++;
    if (offset >= total) offset = 0; // reia de la inceput
  }
}
