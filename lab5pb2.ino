
int MOSI_pin = 11;
int SlaveSelect_pin = 10;
int Clock_pin = 13;

byte max7219_reg_digit0 = 0x01;
byte max7219_reg_intensity = 0x0a;
byte max7219_reg_scanLimit = 0x0b;
byte max7219_reg_shutdown = 0x0c;
byte max7219_reg_displayTest = 0x0f;
byte max7219_reg_decodeMode = 0x09;

void putByte(byte data) {
  for (int i = 7; i >= 0; i--) {
    digitalWrite(Clock_pin, LOW);
    digitalWrite(MOSI_pin, data & (1 << i));
    digitalWrite(Clock_pin, HIGH);
  }
}

void toMax(byte reg, byte val) {
  digitalWrite(SlaveSelect_pin, LOW);
  putByte(reg);
  putByte(val);
  digitalWrite(SlaveSelect_pin, HIGH);
}

// converteste uint64_t in 8 randuri pe matrice
void showUint64(uint64_t pattern) {
  for (int r = 0; r < 8; r++) {
    byte row = (pattern >> (56 - r * 8)) & 0xFF;
    toMax(r + 1, row);
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(MOSI_pin, OUTPUT);
  pinMode(Clock_pin, OUTPUT);
  pinMode(SlaveSelect_pin, OUTPUT);
  digitalWrite(Clock_pin, HIGH);

  toMax(max7219_reg_scanLimit, 0x07);
  toMax(max7219_reg_decodeMode, 0x00);
  toMax(max7219_reg_shutdown, 0x01);
  toMax(max7219_reg_displayTest, 0x00);
  toMax(max7219_reg_intensity, 0x08);


  uint64_t smile = 0x3C42A581A581423CULL; // exemplu
  showUint64(smile);
}

void loop() {
  // asteapta 8 bytes pe serial (un frame)
  if (Serial.available() >= 8) {
    uint64_t frame = 0;
    for (int i = 0; i < 8; i++) {
      byte b = Serial.read();
      frame = (frame << 8) | b;
    }
    showUint64(frame);
  }
}
