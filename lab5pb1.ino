
int MOSI_pin = 11;
int SlaveSelect_pin = 10;
int Clock_pin = 13;

byte max7219_reg_digit0 = 0x01;
byte max7219_reg_intensity = 0x0a;
byte max7219_reg_scanLimit = 0x0b;
byte max7219_reg_shutdown = 0x0c;
byte max7219_reg_displayTest = 0x0f;
byte max7219_reg_decodeMode = 0x09;

byte grid[8];      // stare curenta (fiecare byte = un rand)
byte nextGrid[8];  // generatia urmatoare
byte prevGrid[8];  // pentru detectie stagnare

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

void clearMatrix() {
  for (int i = 1; i <= 8; i++) toMax(i, 0);
}

void showGrid() {
  for (int r = 0; r < 8; r++) {
    toMax(r + 1, grid[r]);
  }
}

// numara vecinii (fara wrap-around)
int countNeighbors(int row, int col) {
  int cnt = 0;
  for (int dr = -1; dr <= 1; dr++) {
    for (int dc = -1; dc <= 1; dc++) {
      if (dr == 0 && dc == 0) continue;
      int nr = row + dr;
      int nc = col + dc;
      if (nr < 0 || nr > 7 || nc < 0 || nc > 7) continue;
      if (grid[nr] & (1 << (7 - nc))) cnt++;
    }
  }
  return cnt;
}

void nextGeneration() {
  for (int r = 0; r < 8; r++) {
    nextGrid[r] = 0;
    for (int c = 0; c < 8; c++) {
      int n = countNeighbors(r, c);
      bool alive = grid[r] & (1 << (7 - c));
      if (alive) {
        if (n == 2 || n == 3) nextGrid[r] |= (1 << (7 - c));
      } else {
        if (n == 3) nextGrid[r] |= (1 << (7 - c));
      }
    }
  }
  // copiaza next in grid
  for (int i = 0; i < 8; i++) grid[i] = nextGrid[i];
}

bool isSame(byte a[8], byte b[8]) {
  for (int i = 0; i < 8; i++) if (a[i] != b[i]) return false;
  return true;
}

void randomInit() {
  randomSeed(analogRead(A0));
  for (int i = 0; i < 8; i++) {
    grid[i] = random(256);
  }
}

void setup() {
  pinMode(MOSI_pin, OUTPUT);
  pinMode(Clock_pin, OUTPUT);
  pinMode(SlaveSelect_pin, OUTPUT);
  digitalWrite(Clock_pin, HIGH);

  toMax(max7219_reg_scanLimit, 0x07);
  toMax(max7219_reg_decodeMode, 0x00);
  toMax(max7219_reg_shutdown, 0x01);
  toMax(max7219_reg_displayTest, 0x00);
  toMax(max7219_reg_intensity, 0x05);

  clearMatrix();
  randomInit();
  showGrid();
  delay(500);
}

void loop() {
  // salveaza stare anterioara
  for (int i = 0; i < 8; i++) prevGrid[i] = grid[i];

  nextGeneration();
  showGrid();

  // daca nu s-a schimbat nimic -> reset
  if (isSame(grid, prevGrid)) {
    delay(1000);
    randomInit();
    showGrid();
    delay(500);
  }

  delay(200); // viteza animatie
}
