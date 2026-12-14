#pragma once
#include "Arduino.h"
#include "Wire.h"
#define SSD1306_SWITCHCAPVCC 2
#define SSD1306_BLACK 0
#define SSD1306_WHITE 1
#define SSD1306_INVERSE 2
void simFrame(const uint8_t *fb);
void simTextWarning(const char *msg);
class Adafruit_SSD1306 : public Print {
public:
  uint8_t fb[64][128];
  int cx = 0, cy = 0, size = 1, color = 1, bg = -1; bool cp = false, wrap = true;
  std::string curText;
  Adafruit_SSD1306(int, int, TwoWire *, int) { memset(fb, 0, sizeof fb); }
  bool begin(int, uint8_t) { return true; }
  void clearDisplay() { memset(fb, 0, sizeof fb); }
  void display() { flushWarn(); simDelay(25); simFrame(&fb[0][0]); }
  void setTextSize(int s) { flushWarn(); size = s; }
  void setTextColor(int c) { color = c; bg = -1; }
  void setTextColor(int c, int b) { color = c; bg = b; }
  void setTextWrap(bool w) { wrap = w; }
  void cp437(bool b) { cp = b; }
  void setCursor(int x, int y) { flushWarn(); cx = x; cy = y; }
  void drawPixel(int x, int y, int c) {
    if (x < 0 || y < 0 || x >= 128 || y >= 64) return;
    if (c == 2) fb[y][x] ^= 1; else fb[y][x] = c;
  }
  void drawFastHLine(int x, int y, int w, int c) { for (int i = 0; i < w; i++) drawPixel(x + i, y, c); }
  void drawFastVLine(int x, int y, int h, int c) { for (int i = 0; i < h; i++) drawPixel(x, y + i, c); }
  void drawLine(int x0, int y0, int x1, int y1, int c) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (;;) { drawPixel(x0, y0, c); if (x0 == x1 && y0 == y1) break; int e2 = 2 * e;
      if (e2 >= dy) { e += dy; x0 += sx; } if (e2 <= dx) { e += dx; y0 += sy; } }
  }
  void drawRect(int x, int y, int w, int h, int c) { drawFastHLine(x, y, w, c); drawFastHLine(x, y + h - 1, w, c); drawFastVLine(x, y + 1, h - 2, c); drawFastVLine(x + w - 1, y + 1, h - 2, c); }
  void fillRect(int x, int y, int w, int h, int c) { for (int j = 0; j < h; j++) drawFastHLine(x, y + j, w, c); }
  bool inRound(int x, int y, int w, int h, int r, int px, int py) {
    int cx_ = px < x + r ? x + r : (px > x + w - 1 - r ? x + w - 1 - r : px);
    int cy_ = py < y + r ? y + r : (py > y + h - 1 - r ? y + h - 1 - r : py);
    return (px - cx_) * (px - cx_) + (py - cy_) * (py - cy_) <= r * r + r;
  }
  void fillRoundRect(int x, int y, int w, int h, int r, int c) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) if (inRound(x, y, w, h, r, i, j)) drawPixel(i, j, c); }
  void drawRoundRect(int x, int y, int w, int h, int r, int c) {
    for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++)
      if (inRound(x, y, w, h, r, i, j) && !(inRound(x + 1, y + 1, w - 2, h - 2, r > 0 ? r - 1 : 0, i, j))) drawPixel(i, j, c);
  }
  void fillCircle(int x, int y, int r, int c) { for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) if (i * i + j * j <= r * r + r) drawPixel(x + i, y + j, c); }
  void drawCircle(int x, int y, int r, int c) { for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) { int d = i * i + j * j; if (d <= r * r + r && d > (r - 1) * (r - 1) + (r - 1)) drawPixel(x + i, y + j, c); } }
  void writeChar(char ch) override;
  void flushWarn();
};
