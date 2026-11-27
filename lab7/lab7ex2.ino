#include <SPI.h>
#include "SdFat.h"
// #include <TMRpcm.h>

const uint8_t chipSelect = 4;
// const int speakerPin = 9;

SdFat sd;
// TMRpcm audio;

char playlistFile[] = "/playlist.txt";
bool isPlaying = false;
bool randomMode = false;
int currentIndex = 0;

void setup() {
  Serial.begin(9600);
  while (!Serial);

  if (!sd.begin(chipSelect, SD_SCK_MHZ(50))) {
    Serial.println(F("SD fail"));
    return;
  }
  // audio.speakerPin = speakerPin;
  Serial.println(F("WAV Player ready"));
  Serial.println(F("Comenzi: MAKE | PLAY 0 | PLAY 1 | STOP | NEXT | PREV | LIST"));
}

void makePlaylist() {
  Serial.println(F("MAKE: scanare..."));
  SdFile root, f;
  if (root.open("/")) {
    SdFile out;
    if (out.open(playlistFile, O_WRONLY | O_CREAT | O_TRUNC)) {
      while (f.openNext(&root, O_RDONLY)) {
        char name[64];
        f.getName(name, sizeof(name));
        f.close();
      }
      out.close();
    }
    root.close();
  }
  Serial.println(F("Playlist generat (schelet)"));
}

void playNext(bool force) {
  Serial.println(F("PLAY / NEXT"));
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();

    if (cmd == "MAKE") {
      makePlaylist();
    } else if (cmd.startsWith("PLAY")) {
      randomMode = (cmd.indexOf('1') > 0);
      isPlaying = true;
      playNext(false);
    } else if (cmd == "STOP") {
      isPlaying = false;
      // audio.stopPlayback();
      Serial.println(F("STOP"));
    } else if (cmd == "NEXT") {
      playNext(true);
    } else if (cmd == "PREV") {
      Serial.println(F("PREV"));
    } else if (cmd == "LIST") {
      Serial.println(F("LIST"));
    }
  }
}
