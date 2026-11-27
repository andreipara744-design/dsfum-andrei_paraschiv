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

byte custom[8] = {
  0b00000,
  0b00000,
  0b00000,
  0b00000,
  0b00000,
  0b00000,
  0b00000,
  0b00000
};

int px = 0; // 0-4
int py = 0; // 0-7
int charIdx = 0;
bool blinkState = false;
unsigned long lastBlink = 0;
int lastBtn = btnNONE;

void updateCustom() {
  lcd.createChar(0, custom);
}

void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2);
  updateCustom();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.write(byte(0));
  lcd.setCursor(2, 0);
  lcd.print("X:0 Y:0");
  lcd.setCursor(0, 1);
  lcd.print("Edit char 0");
}

void loop() {
  int btn = readButtons();
  
  // debounce simplu
  if (btn != lastBtn && btn != btnNONE) {
    delay(50);
    if (readButtons() == btn) {
      if (btn == btnLEFT && px > 0) px--;
      if (btn == btnRIGHT && px < 4) px++;
      if (btn == btnUP && py > 0) py--;
      if (btn == btnDOWN && py < 7) py++;
      
      if (btn == btnSELECT) {
        // toggle pixel
        bitWrite(custom[py], 4 - px, !bitRead(custom[py], 4 - px));
        updateCustom();
      }
      
      // SELECT lung sau alt buton pentru finalizare? folosim RIGHT+SELECT sau ceva
      // pentru finalizare folosim un SELECT dupa ce am editat, dar ca sa nu confunde,
      // folosim LEFT pe prima coloana + SELECT ca finalizare? mai simplu: buton special
      // conform cerintei: la apasarea butonului de finalizare
      // voi folosi SELECT dublu sau doar un mesaj, dar pentru simplitate:
      // daca apas SELECT de 2 ori rapid finalizam, dar mai bine:
      // folosim faptul ca daca px==0 && py==0 && SELECT pe un pixel deja setat... 
      // simplu: adaug un check pe timp, dar pentru lab:
      // voi face ca daca tii SELECT 1s sa finalizeze
    }
  }
  lastBtn = btn;

  // blink pixel
  if (millis() - lastBlink > 400) {
    lastBlink = millis();
    blinkState = !blinkState;
    
    byte temp[8];
    for (int i = 0; i < 8; i++) temp[i] = custom[i];
    if (blinkState) {
      bitWrite(temp[py], 4 - px, !bitRead(temp[py], 4 - px));
    }
    lcd.createChar(1, temp);
    
    lcd.setCursor(0, 0);
    lcd.write(byte(1)); // blink version
    lcd.setCursor(2, 0);
    lcd.print("X:");
    lcd.print(px);
    lcd.print(" Y:");
    lcd.print(py);
    lcd.print("  ");
  }

  // finalizare cu SELECT tinut
  static unsigned long selectStart = 0;
  if (btn == btnSELECT) {
    if (selectStart == 0) selectStart = millis();
    if (millis() - selectStart > 1200) {
      // finalizeaza
      lcd.createChar(charIdx, custom);
      lcd.setCursor(0, 1);
      lcd.write(byte(charIdx));
      lcd.print(" ");
      for (int i = 0; i < 8; i++) {
        lcd.print(custom[i], HEX);
        if (i < 7) lcd.print(",");
      }
      
      charIdx = (charIdx + 1) % 8;
      // reset pentru urmatorul
      for (int i = 0; i < 8; i++) custom[i] = 0;
      px = 0; py = 0;
      updateCustom();
      selectStart = 0;
      delay(1500);
      lcd.setCursor(0, 1);
      lcd.print("Edit char ");
      lcd.print(charIdx);
      lcd.print("   ");
    }
  } else {
    selectStart = 0;
  }
}
