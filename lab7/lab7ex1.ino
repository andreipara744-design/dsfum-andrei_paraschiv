#include <SPI.h>
#include "SdFat.h"

const uint8_t chipSelect = 4;

SdFat sd;
SdFile dir;
SdFile file;

char cwd[128] = "/";
char cmdBuf[256];
int cmdIdx = 0;

int myStrlen(const char *s) {
  int i = 0;
  while (s[i]) i++;
  return i;
}

void myStrcpy(char *dest, const char *src) {
  int i = 0;
  while (src[i]) {
    dest[i] = src[i];
    i++;
  }
  dest[i] = 0;
}

void myStrcat(char *dest, const char *src) {
  int i = myStrlen(dest);
  int j = 0;
  while (src[j] && i < 126) {
    dest[i++] = src[j++];
  }
  dest[i] = 0;
}

int myStrcmp(const char *a, const char *b) {
  int i = 0;
  while (a[i] && b[i] && a[i] == b[i]) i++;
  return (unsigned char)a[i] - (unsigned char)b[i];
}

int startsWith(const char *str, const char *prefix) {
  while (*prefix) {
    if (*str++ != *prefix++) return 0;
  }
  return 1;
}

void trim(char *s) {
  int start = 0;
  while (s[start] == ' ' || s[start] == '\t') start++;
  if (start > 0) {
    int i = 0;
    while (s[start + i]) {
      s[i] = s[start + i];
      i++;
    }
    s[i] = 0;
  }
  int len = myStrlen(s);
  while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' || s[len - 1] == '\r' || s[len - 1] == '\n')) {
    s[--len] = 0;
  }
}

void resolvePath(const char *input, char *out) {
  if (input[0] == '/') {
    myStrcpy(out, input);
  } else {
    myStrcpy(out, cwd);
    if (myStrcmp(input, ".") == 0) {
    } else if (myStrcmp(input, "..") == 0) {
      int len = myStrlen(out);
      if (len > 1) {
        out[len - 1] = 0;
        while (len > 1 && out[len - 1] != '/') {
          out[--len] = 0;
        }
      }
    } else {
      myStrcat(out, input);
    }
  }
}

uint8_t crc4(const uint8_t *data, uint32_t len) {
  uint8_t crc = 0;
  for (uint32_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (int b = 0; b < 8; b++) {
      if (crc & 0x80)
        crc = (crc << 1) ^ 0x17;
      else
        crc <<= 1;
    }
  }
  return crc & 0x0F;
}

uint16_t read16(SdFile &f) {
  uint16_t result;
  ((uint8_t *)&result)[0] = f.read();
  ((uint8_t *)&result)[1] = f.read();
  return result;
}

uint32_t read24(SdFile &f) {
  uint32_t result = 0;
  ((uint8_t *)&result)[0] = f.read();
  ((uint8_t *)&result)[1] = f.read();
  ((uint8_t *)&result)[2] = f.read();
  return result;
}

uint32_t read32(SdFile &f) {
  uint32_t result;
  ((uint8_t *)&result)[0] = f.read();
  ((uint8_t *)&result)[1] = f.read();
  ((uint8_t *)&result)[2] = f.read();
  ((uint8_t *)&result)[3] = f.read();
  return result;
}

char get_color_specific_char(unsigned int pixel) {
  unsigned char r, g, b, i, minim, k;
  unsigned int temp = pixel;
  char folosite[16] = {'x', '@', '-', '+', '$', '%', '^', '&', '*', ';', '/', ' ', '?', '#', '~', '.'};
  unsigned char rr[16] = {0, 0, 0, 0, 128, 128, 128, 192, 128, 0, 0, 0, 255, 255, 255, 255};
  unsigned char gg[16] = {0, 0, 128, 128, 0, 0, 128, 192, 128, 0, 255, 255, 0, 0, 255, 255};
  unsigned char bb[16] = {0, 128, 0, 128, 0, 128, 0, 192, 128, 255, 0, 255, 0, 255, 0, 255};
  unsigned char cnr[16];

  b = temp;
  temp >>= 8;
  g = temp;
  temp >>= 8;
  r = temp;

  for (i = 0; i < 16; i++)
    cnr[i] = (abs(r - rr[i]) + abs(g - gg[i]) + abs(b - bb[i])) / 3;

  minim = cnr[0];
  k = 0;
  for (i = 1; i < 16; i++) {
    if (cnr[i] < minim) {
      minim = cnr[i];
      k = i;
    }
  }
  return folosite[k];
}

void printBmpAscii(const char *fname) {
  SdFile bmpFile;
  if (!bmpFile.open(fname, O_RDONLY)) {
    Serial.println(F("Nu am gasit fisierul BMP"));
    return;
  }

  if (read16(bmpFile) != 0x4D42) {
    Serial.println(F("Nu e BMP valid"));
    bmpFile.close();
    return;
  }

  read32(bmpFile);
  read32(bmpFile);
  uint32_t start_pos = read32(bmpFile);
  read32(bmpFile);
  uint32_t bmpWidth = read32(bmpFile);
  uint32_t bmpHeight = read32(bmpFile);

  uint32_t linesize = bmpWidth * 3 + (bmpWidth % 4);

  if (read16(bmpFile) != 1 || read16(bmpFile) != 24 || read32(bmpFile) != 0) {
    Serial.println(F("Format BMP nesuportat (doar 24-bit)"));
    bmpFile.close();
    return;
  }

  for (uint32_t i = 0; i < bmpHeight; i += 2) {
    bmpFile.seekSet(start_pos + linesize * (bmpHeight - 1 - i));
    for (uint32_t j = 0; j < bmpWidth; j++) {
      uint32_t pixel = read24(bmpFile);
      Serial.print(get_color_specific_char(pixel));
    }
    Serial.println();
  }
  bmpFile.close();
}

void cmd_ls() {
  SdFile d;
  if (!d.open(cwd, O_RDONLY)) {
    Serial.println(F("Nu pot deschide directorul curent"));
    return;
  }

  SdFile f;
  while (f.openNext(&d, O_RDONLY)) {
    char name[64];
    f.getName(name, sizeof(name));

    if (f.isDir())
      Serial.print(F("d "));
    else
      Serial.print(F("f "));

    Serial.print(f.fileSize());
    Serial.print(F("  "));
    f.printModifyDateTime(&Serial);
    Serial.print(F("  "));
    Serial.println(name);
    f.close();
  }
  d.close();
}

void cmd_cd(const char *arg) {
  if (!arg || arg[0] == 0) {
    Serial.println(cwd);
    return;
  }

  char newPath[128];
  resolvePath(arg, newPath);

  int len = myStrlen(newPath);
  if (len > 0 && newPath[len - 1] != '/')
    myStrcat(newPath, "/");

  SdFile test;
  if (!test.open(newPath, O_RDONLY) || !test.isDir()) {
    if (len > 0 && newPath[len] == '/') newPath[len] = 0;
    if (!test.open(newPath, O_RDONLY) || !test.isDir()) {
      Serial.println(F("Director inexistent"));
      return;
    }
    myStrcat(newPath, "/");
  }
  test.close();

  myStrcpy(cwd, newPath);
  Serial.println(cwd);
}

void cmd_mkdir(const char *arg) {
  if (!arg || arg[0] == 0) {
    Serial.println(F("mkdir <nume>"));
    return;
  }
  char path[128];
  resolvePath(arg, path);
  if (sd.mkdir(path))
    Serial.println(F("OK"));
  else
    Serial.println(F("Eroare la creare director"));
}

void cmd_rmdir(const char *arg) {
  if (!arg || arg[0] == 0) {
    Serial.println(F("rmdir <nume>"));
    return;
  }
  char path[128];
  resolvePath(arg, path);
  if (sd.rmdir(path))
    Serial.println(F("OK"));
  else
    Serial.println(F("Eroare la stergere (poate nu e gol?)"));
}

void cmd_cat(const char *arg) {
  if (!arg || arg[0] == 0) {
    Serial.println(F("cat <fisier>"));
    return;
  }
  char path[128];
  resolvePath(arg, path);

  int len = myStrlen(path);
  int isBmp = 0;
  if (len > 4) {
    if ((path[len - 3] == 'b' || path[len - 3] == 'B') &&
        (path[len - 2] == 'm' || path[len - 2] == 'M') &&
        (path[len - 1] == 'p' || path[len - 1] == 'P')) {
      isBmp = 1;
    }
  }

  if (isBmp) {
    printBmpAscii(path);
    return;
  }

  SdFile f;
  if (!f.open(path, O_RDONLY)) {
    Serial.println(F("Fisier inexistent"));
    return;
  }
  while (f.available()) {
    Serial.write(f.read());
  }
  Serial.println();
  f.close();
}

void cmd_echo(const char *line) {
  const char *p = line;
  while (*p == ' ') p++;

  char content[180];
  char filename[64];
  content[0] = 0;
  filename[0] = 0;

  if (*p == '"') {
    p++;
    int i = 0;
    while (*p && *p != '"' && i < 178) {
      content[i++] = *p++;
    }
    content[i] = 0;
    if (*p == '"') p++;
  } else {
    int i = 0;
    while (*p && *p != '>' && i < 178) {
      content[i++] = *p++;
    }
    content[i] = 0;
    while (i > 0 && content[i - 1] == ' ') content[--i] = 0;
  }

  while (*p == ' ') p++;
  if (*p != '>') {
    Serial.println(F("Sintaxa: echo \"text\" > fisier.txt"));
    return;
  }
  p++;
  while (*p == ' ') p++;
  myStrcpy(filename, p);
  trim(filename);

  if (filename[0] == 0) {
    Serial.println(F("Lipseste numele fisierului"));
    return;
  }

  char path[128];
  resolvePath(filename, path);

  SdFile f;
  if (!f.open(path, O_WRONLY | O_CREAT | O_TRUNC)) {
    Serial.println(F("Nu pot crea fisierul"));
    return;
  }
  f.println(content);
  f.close();
  Serial.println(F("OK"));
}

void findRecursive(SdFile &parent, const char *target, char *currentPath) {
  SdFile f;
  while (f.openNext(&parent, O_RDONLY)) {
    char name[64];
    f.getName(name, sizeof(name));

    char full[160];
    myStrcpy(full, currentPath);
    myStrcat(full, name);

    if (myStrcmp(name, target) == 0) {
      Serial.println(full);
    }

    if (f.isDir()) {
      myStrcat(full, "/");
      SdFile sub;
      if (sub.open(full, O_RDONLY)) {
        findRecursive(sub, target, full);
        sub.close();
      }
    }
    f.close();
  }
}

void cmd_find(const char *arg) {
  if (!arg || arg[0] == 0) {
    Serial.println(F("find <nume_fisier>"));
    return;
  }
  SdFile root;
  if (!root.open(cwd, O_RDONLY)) {
    Serial.println(F("Eroare director curent"));
    return;
  }
  char startPath[128];
  myStrcpy(startPath, cwd);
  findRecursive(root, arg, startPath);
  root.close();
}

void cmd_cp(const char *arg) {
  char src[80], dest[80];
  src[0] = dest[0] = 0;

  int i = 0, j = 0;
  while (arg[i] && arg[i] != ' ') {
    src[j++] = arg[i++];
  }
  src[j] = 0;
  while (arg[i] == ' ') i++;
  j = 0;
  while (arg[i]) {
    dest[j++] = arg[i++];
  }
  dest[j] = 0;

  if (src[0] == 0 || dest[0] == 0) {
    Serial.println(F("cp <sursa> <dest>"));
    return;
  }

  char srcPath[128], destPath[128];
  resolvePath(src, srcPath);
  resolvePath(dest, destPath);

  SdFile testDest;
  if (testDest.open(destPath, O_RDONLY) && testDest.isDir()) {
    const char *base = src;
    for (int k = 0; src[k]; k++) {
      if (src[k] == '/') base = src + k + 1;
    }
    int len = myStrlen(destPath);
    if (destPath[len - 1] != '/') myStrcat(destPath, "/");
    myStrcat(destPath, base);
  }
  testDest.close();

  SdFile in, out;
  if (!in.open(srcPath, O_RDONLY)) {
    Serial.println(F("Sursa nu exista"));
    return;
  }
  if (!out.open(destPath, O_WRONLY | O_CREAT | O_TRUNC)) {
    Serial.println(F("Nu pot crea destinatia"));
    in.close();
    return;
  }

  uint8_t buf[64];
  int n;
  while ((n = in.read(buf, sizeof(buf))) > 0) {
    out.write(buf, n);
  }
  in.close();
  out.close();
  Serial.println(F("Copiat"));
}

void cmd_crc(const char *arg) {
  if (!arg || arg[0] == 0) {
    Serial.println(F("crc <fisier>"));
    return;
  }
  char path[128];
  resolvePath(arg, path);

  SdFile f;
  if (!f.open(path, O_RDONLY)) {
    Serial.println(F("Fisier inexistent"));
    return;
  }

  uint8_t buf[64];
  uint8_t crc = 0;
  int n;
  while ((n = f.read(buf, sizeof(buf))) > 0) {
    for (int i = 0; i < n; i++) {
      crc ^= buf[i];
      for (int b = 0; b < 8; b++) {
        if (crc & 0x80) crc = (crc << 1) ^ 0x17;
        else crc <<= 1;
      }
    }
  }
  f.close();
  Serial.print(F("CRC-4: "));
  Serial.println(crc & 0x0F, HEX);
}

void processCommand(char *line) {
  trim(line);
  if (line[0] == 0) return;

  if (myStrcmp(line, "ls") == 0) {
    cmd_ls();
  } else if (startsWith(line, "cd ")) {
    cmd_cd(line + 3);
  } else if (myStrcmp(line, "cd") == 0 || myStrcmp(line, "cd .") == 0) {
    cmd_cd(".");
  } else if (startsWith(line, "mkdir ")) {
    cmd_mkdir(line + 6);
  } else if (startsWith(line, "rmdir ")) {
    cmd_rmdir(line + 6);
  } else if (startsWith(line, "cat ")) {
    cmd_cat(line + 4);
  } else if (startsWith(line, "echo ")) {
    cmd_echo(line + 5);
  } else if (startsWith(line, "find ")) {
    cmd_find(line + 5);
  } else if (startsWith(line, "cp ")) {
    cmd_cp(line + 3);
  } else if (startsWith(line, "crc ")) {
    cmd_crc(line + 4);
  } else if (myStrcmp(line, "help") == 0) {
    Serial.println(F("Comenzi: ls, cd, mkdir, rmdir, cat, echo \"txt\" > f, find, cp, crc"));
  } else {
    Serial.println(F("Comanda necunoscuta. help pentru lista."));
  }
}

void setup() {
  Serial.begin(9600);
  while (!Serial) {
    ;
  }

  Serial.println(F("Initializare SD..."));
  if (!sd.begin(chipSelect, SD_SCK_MHZ(50))) {
    Serial.println(F("Eroare SD. Verifica cardul / formatarea FAT16/32."));
    return;
  }
  Serial.println(F("SD OK"));
  Serial.print(F("cwd: "));
  Serial.println(cwd);
  Serial.println(F("Scrie 'help' pentru comenzi."));
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (cmdIdx > 0) {
        cmdBuf[cmdIdx] = 0;
        processCommand(cmdBuf);
        cmdIdx = 0;
      }
    } else if (cmdIdx < (int)sizeof(cmdBuf) - 1) {
      cmdBuf[cmdIdx++] = c;
    }
  }
}
