#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

#define TFT_CS  5
#define TFT_DC  2
#define TFT_RST 4
Adafruit_ST7735 tft(TFT_CS, TFT_DC, TFT_RST);

#define GREY 0xC618

uint16_t theme = 0x1EEC;             // green until a song arrives
String state = "WAITING", title = "", artist = "";
int pos = 0, dur = 0;
uint16_t row[64];

// theme colour fading to black, top to bottom
uint16_t bg(int y) {
  int f = (127 - y) * 45 / 127;
  int r = ((theme >> 11) & 31) * f / 100;
  int g = ((theme >> 5) & 63) * f / 100;
  int b = (theme & 31) * f / 100;
  return (r << 11) | (g << 5) | b;
}

void clearArea(int x, int y, int w, int h) {
  for (int i = y; i < y + h; i++) tft.drawFastHLine(x, i, w, bg(i));
}

void drawButton() {
  tft.fillCircle(36, 92, 14, theme);
  if (state == "PLAYING") {
    tft.fillRect(30, 85, 4, 15, ST77XX_BLACK);
    tft.fillRect(39, 85, 4, 15, ST77XX_BLACK);
  } else {
    tft.fillTriangle(32, 84, 32, 100, 44, 92, ST77XX_BLACK);
  }
  clearArea(0, 112, 72, 10);
  tft.setTextColor(theme);
  tft.setCursor(36 - state.length() * 3, 112);
  tft.print(state);
}

void printTime(int x, int s) {
  tft.setCursor(x, 90);
  tft.printf("%d:%02d", s / 60, s % 60);
}

void drawProgress() {
  int w = dur > 0 ? constrain((long)pos * 76 / dur, 0L, 76L) : 0;
  clearArea(72, 75, 86, 24);
  tft.drawFastHLine(76, 80, 76, GREY);
  tft.fillRect(76, 79, w, 3, theme);
  tft.fillCircle(76 + w, 80, 3, ST77XX_WHITE);
  tft.setTextColor(ST77XX_WHITE);
  printTime(74, pos);
  printTime(130, dur);
}

void drawTrack() {
  clearArea(72, 22, 88, 50);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(74, 24);
  tft.print(title.substring(0, 14));
  if (title.length() > 14) {
    String rest = title.substring(14, 28);
    rest.trim();
    tft.setCursor(74, 34);
    tft.print(rest);
  }
  tft.setTextColor(theme);
  tft.setCursor(74, 54);
  tft.print(artist.substring(0, 14));
}

void drawAll() {
  clearArea(0, 0, 160, 128);
  tft.drawRect(3, 3, 66, 66, theme);
  tft.fillCircle(77, 9, 3, theme);
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(84, 6);
  tft.print("SPOTIFY");
  tft.drawFastHLine(74, 18, 82, theme);
  drawTrack();
  drawButton();
  drawProgress();
}

void equalizer() {
  clearArea(134, 4, 22, 12);
  for (int i = 0; i < 4; i++) {
    int h = state == "PLAYING" ? random(3, 12) : 3;
    tft.fillRect(136 + i * 5, 16 - h, 3, h, theme);
  }
}

void setup() {
  Serial.setRxBufferSize(10000);
  Serial.begin(115200);
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);
  tft.setTextWrap(false);
  drawAll();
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
    if (sep >= 0) {
      title = line.substring(6, sep);
      artist = line.substring(sep + 1);
      drawTrack();
    }
  } else if (line.startsWith("THEME:")) {
    theme = line.substring(6).toInt();
    drawAll();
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