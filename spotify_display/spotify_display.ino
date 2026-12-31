#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

#define TFT_CS  5
#define TFT_DC  2
#define TFT_RST 4
Adafruit_ST7735 tft(TFT_CS, TFT_DC, TFT_RST);

#define BG     0x0006   // dark navy
#define ACCENT 0x1DCA   // green
#define GREY   0x8410

String state = "WAITING";
int pos = 0, dur = 0;
uint16_t row[64];

void drawButton() {
  tft.fillCircle(36, 92, 14, ACCENT);
  if (state == "PLAYING") {          // pause icon
    tft.fillRect(30, 85, 4, 15, BG);
    tft.fillRect(39, 85, 4, 15, BG);
  } else {                           // play icon
    tft.fillTriangle(32, 84, 32, 100, 44, 92, BG);
  }
  tft.fillRect(0, 112, 72, 10, BG);
  tft.setTextColor(ACCENT);
  tft.setCursor(36 - state.length() * 3, 112);
  tft.print(state);
}

void printTime(int x, int s) {
  tft.setCursor(x, 90);
  tft.printf("%d:%02d", s / 60, s % 60);
}

void drawProgress() {
  int w = dur > 0 ? constrain((long)pos * 76 / dur, 0L, 76L) : 0;
  tft.fillRect(72, 75, 86, 24, BG);
  tft.drawFastHLine(76, 80, 76, GREY);
  tft.fillRect(76, 79, w, 3, ACCENT);
  tft.fillCircle(76 + w, 80, 3, ST77XX_WHITE);
  tft.setTextColor(ST77XX_WHITE);
  printTime(74, pos);
  printTime(130, dur);
}

void drawTrack(String title, String artist) {
  tft.fillRect(72, 22, 88, 50, BG);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(74, 24);
  tft.print(title.substring(0, 14));
  if (title.length() > 14) {
    String rest = title.substring(14, 28);
    rest.trim();
    tft.setCursor(74, 34);
    tft.print(rest);
  }
  tft.setTextColor(GREY);
  tft.setCursor(74, 54);
  tft.print(artist.substring(0, 14));
}

void equalizer() {
  tft.fillRect(134, 4, 22, 12, BG);
  for (int i = 0; i < 4; i++) {
    int h = state == "PLAYING" ? random(3, 12) : 3;
    tft.fillRect(136 + i * 5, 16 - h, 3, h, ACCENT);
  }
}

void setup() {
  Serial.setRxBufferSize(10000);     // must be before begin
  Serial.begin(115200);
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);
  tft.setTextWrap(false);
  tft.fillScreen(BG);
  tft.drawRect(3, 3, 66, 66, GREY);
  tft.fillCircle(77, 9, 3, ACCENT);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(84, 6);
  tft.print("SPOTIFY");
  tft.drawFastHLine(74, 18, 82, GREY);
  drawButton();
  drawProgress();
}

void loop() {
  static unsigned long last = 0;
  if (millis() - last > 200) {
    last = millis();
    equalizer();
  }
  if (!Serial.available()) return;

  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line.startsWith("TRACK:")) {
    int sep = line.indexOf('|');
    if (sep >= 0) drawTrack(line.substring(6, sep), line.substring(sep + 1));
  } else if (line.startsWith("STATE:")) {
    state = line.substring(6);
    drawButton();
  } else if (line.startsWith("TIME:")) {
    int sep = line.indexOf('|');
    pos = line.substring(5, sep).toInt();
    dur = line.substring(sep + 1).toInt();
    drawProgress();
  } else if (line == "ART") {
    for (int y = 0; y < 64; y++) {
      if (Serial.readBytes((uint8_t*)row, 128) != 128) break;
      tft.drawRGBBitmap(4, 4 + y, row, 64, 1);
    }
  }
}