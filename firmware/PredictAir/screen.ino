// OLED user interface (128 x 64)
//
//   +------------------------------+
//   | WARNING        [person][win] |  header: level + room icons (yellow on two-colour OLEDs)
//   |------------------------------|
//   | PM2.5   ~~~/^^^^ : - - - o   |  big PM2.5, last-minute graph, dashed 5-min forecast,
//   |  18     . . . . . . . . . .  |  dotted line = ALERT limit
//   | VENT [#######.....]    62%   |  ventilation need
//   | Humidity +5%                 |  info line (rotates every 3 s) or demo caption
//   +------------------------------+

int infoPage = 0;
unsigned long infoPageMs = 0;

bool i2cFound(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

void screenBegin() {
  if (!i2cFound(oledAddress) && i2cFound(0x3D)) oledAddress = 0x3D;   // some modules use 0x3D
  oledFound = i2cFound(oledAddress);
  oled.begin(SSD1306_SWITCHCAPVCC, oledAddress);
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextWrap(false);
  oled.cp437(true);   // enables the ° symbol (char 248)
}

void centerText(const char *text, int y, int size) {
  oled.setTextSize(size);
  int width = strlen(text) * 6 * size;
  oled.setCursor((128 - width) / 2, y);
  oled.print(text);
}

// --- Full-screen messages ------------------------------------------------------------

void screenSplash() {
  oled.clearDisplay();
  oled.drawRoundRect(0, 0, 128, 64, 6, SSD1306_WHITE);
  centerText("PredictAir", 12, 2);
  oled.drawFastHLine(24, 32, 80, SSD1306_WHITE);
  centerText("Smart ventilation", 38, 1);
  centerText("that predicts", 48, 1);
  oled.display();
  delay(1800);
}

void screenMessage(const char *title, const char *line) {
  oled.clearDisplay();
  centerText(title, 12, 2);
  centerText(line, 40, 1);
  oled.display();
}

void screenTest(int step, const char *part) {
  oled.clearDisplay();
  centerText("SELF-TEST", 0, 2);
  centerText(part, 24, 2);
  for (int i = 1; i <= 5; i++) {               // progress dots
    int x = 34 + (i - 1) * 15;
    if (i <= step) oled.fillCircle(x, 54, 4, SSD1306_WHITE);
    else oled.drawCircle(x, 54, 4, SSD1306_WHITE);
  }
  oled.display();
}

// --- Icons ---------------------------------------------------------------------------

void iconPerson(int x, int y, bool moving) {
  oled.fillCircle(x + 4, y + 3, 2, SSD1306_WHITE);
  if (moving) oled.fillRoundRect(x + 1, y + 7, 7, 7, 2, SSD1306_WHITE);
  else oled.drawRoundRect(x + 1, y + 7, 7, 7, 2, SSD1306_WHITE);
}

void iconWindow(int x, int y) {
  oled.drawRect(x, y + 1, 11, 13, SSD1306_WHITE);
  if (windowAngle <= WINDOW_SHUT + 5) {                       // shut: window cross
    oled.drawFastVLine(x + 5, y + 1, 13, SSD1306_WHITE);
    oled.drawFastHLine(x, y + 7, 11, SSD1306_WHITE);
  } else if (windowAngle < WINDOW_OPEN - 5) {                 // half: one sash tilted
    oled.drawLine(x + 1, y + 2, x + 9, y + 12, SSD1306_WHITE);
  } else {                                                    // open: both sashes out
    oled.drawLine(x + 1, y + 2, x + 5, y + 12, SSD1306_WHITE);
    oled.drawLine(x + 9, y + 2, x + 5, y + 12, SSD1306_WHITE);
  }
}

void iconSignal(int x, int y, bool online) {
  for (int i = 0; i < 3; i++) {
    int h = 4 + i * 4;
    if (online) oled.fillRect(x + i * 4, y + 14 - h, 3, h, SSD1306_WHITE);
    else oled.drawRect(x + i * 4, y + 14 - h, 3, h, SSD1306_WHITE);
  }
}

// --- Building blocks ------------------------------------------------------------------

void drawHeader(const char *word) {
  oled.setTextSize(2);
  oled.setCursor(0, 0);
  oled.print(word);

  if (learning && !demoActive) return;

  if (demoActive) {                             // demo badge instead of icons
    oled.fillRoundRect(98, 0, 30, 15, 3, SSD1306_WHITE);
    oled.setTextColor(SSD1306_BLACK);
    oled.setTextSize(1);
    oled.setCursor(101, 0);
    oled.print("DEMO");
    oled.setCursor(104, 8);
    oled.printf("%d/%d", demoScene + 1, demoSceneCount());
    oled.setTextColor(SSD1306_WHITE);
    if (input.occupied || input.motion) iconPerson(87, 0, input.motion);
    return;
  }

  int x = 127;
  if (cloudEnabled()) { x -= 11; iconSignal(x, 0, cloudOnline()); x -= 3; }
  x -= 11; iconWindow(x, 0); x -= 3;
  if (input.occupied || input.motion) { x -= 9; iconPerson(x, 0, input.motion); }
}

float graphY(float value, float lo, float hi, int top, int height) {
  return top + height - 1 - (value - lo) * (height - 1) / (hi - lo);
}

// Last minute of PM2.5 (solid), 5-minute forecast (dashed) and the ALERT limit (dotted)
void drawGraph(int left, int top, int width, int height) {
  int nowX = left + width - 22;
  float base = orDefault(basePm, 8);
  float alertLine = base + PM_ALERT_RISE;
  float forecast = orDefault(input.pmForecast, orDefault(input.pm25, base));

  float lo = base, hi = alertLine;
  for (int i = 0; i < historyCount; i++) {
    lo = min(lo, pmHistory[i]);
    hi = max(hi, pmHistory[i]);
  }
  lo = min(lo, forecast);
  hi = max(hi, forecast) + 2;
  lo = max(0.0f, lo - 2);

  int alertY = graphY(alertLine, lo, hi, top, height);
  for (int x = left; x < left + width; x += 3) oled.drawPixel(x, alertY, SSD1306_WHITE);
  for (int y = top; y < top + height; y += 2) oled.drawPixel(nowX, y, SSD1306_WHITE);
  oled.drawFastHLine(left, top + height, width, SSD1306_WHITE);

  if (historyCount < 2) return;
  int span = nowX - left;
  int startX = nowX - (historyCount - 1) * span / (HISTORY_LEN - 1);
  for (int i = 1; i < historyCount; i++) {
    int x0 = startX + (i - 1) * span / (HISTORY_LEN - 1);
    int x1 = startX + i * span / (HISTORY_LEN - 1);
    oled.drawLine(x0, graphY(pmHistory[i - 1], lo, hi, top, height),
                  x1, graphY(pmHistory[i], lo, hi, top, height), SSD1306_WHITE);
  }

  if (isnan(input.pmForecast)) return;                        // no forecast without data
  int lastY = graphY(pmHistory[historyCount - 1], lo, hi, top, height);
  int futureY = graphY(forecast, lo, hi, top, height);
  int endX = left + width - 1;
  for (int x = nowX; x <= endX; x++) {                        // dashed forecast line
    if ((x - nowX) % 4 < 2) oled.drawPixel(x, lastY + (futureY - lastY) * (x - nowX) / (endX - nowX), SSD1306_WHITE);
  }
  oled.fillCircle(endX - 1, futureY, 2, SSD1306_WHITE);
}

void drawPmValue() {
  oled.setTextSize(1);
  oled.setCursor(0, 18);
  oled.print("PM2.5");
  oled.setTextSize(2);
  oled.setCursor(0, 28);
  if (isnan(input.pm25)) oled.print("--");
  else oled.print(min(999, (int)round(input.pm25)));
}

void drawVentBar(int y) {
  oled.setTextSize(1);
  oled.setCursor(0, y);
  oled.print("VENT");
  int left = 27, width = 72;
  oled.drawRoundRect(left, y - 1, width, 9, 2, SSD1306_WHITE);
  oled.fillRect(left + 2, y + 1, (width - 4) * ventNeed / 100, 5, SSD1306_WHITE);
  int warnX = left + 2 + (width - 4) * WARN_AT / 100;
  oled.drawFastVLine(warnX, y + 1, 5, SSD1306_INVERSE);       // marks where WARNING starts
  oled.setCursor(104, y);
  oled.printf("%3d%%", ventNeed);
}

void drawInfoLine() {
  if (millis() - infoPageMs > 3000) {
    infoPageMs = millis();
    infoPage = (infoPage + 1) % 3;
  }
  oled.setTextSize(1);
  oled.setCursor(0, 56);
  if (infoPage == 0) {
    if (!pmHealthy) oled.print("PM fan: check 5 V");
    else if (pmFails >= 5) oled.print("PM sensor: no data");
    else if (!pmReady) oled.print("PM sensor: starting");
    else oled.print(reason);
  } else if (infoPage == 1) {
    if (isnan(input.pmForecast)) oled.print("Forecast: waiting");
    else oled.printf("In 5 min: %.0f ug/m3", input.pmForecast);
  } else {
    if (isnan(input.temperature)) oled.print("--.-\xF8" "C  --%RH");
    else oled.printf("%.1f\xF8" "C  %.0f%%RH", input.temperature, input.humidity);
    oled.printf("  %s", windowName());
  }
}

void drawCaption(const char *text) {
  oled.fillRect(0, 55, 128, 9, SSD1306_WHITE);
  oled.setTextColor(SSD1306_BLACK);
  oled.setTextSize(1);
  oled.setCursor((128 - (int)strlen(text) * 6) / 2, 56);
  oled.print(text);
  oled.setTextColor(SSD1306_WHITE);
}

// --- Screens --------------------------------------------------------------------------

void drawLearning() {
  drawHeader("LEARNING");
  oled.setTextSize(1);
  oled.setCursor(0, 20);
  oled.print("Measuring normal air");
  oled.setCursor(0, 30);
  oled.print("in this room...");
  int p = learnProgress();
  oled.drawRoundRect(0, 41, 128, 9, 2, SSD1306_WHITE);
  oled.fillRect(2, 43, 124 * p / 100, 5, SSD1306_WHITE);
  oled.setCursor(0, 56);
  oled.printf("%2lus left  BOOT=demo", (LEARN_MS - min(LEARN_MS, millis() - learnStartMs)) / 1000);
}

void drawMain() {
  drawHeader(levelName(level));
  drawPmValue();
  drawGraph(44, 18, 84, 26);
  drawVentBar(47);
  if (demoActive) drawCaption(demoCaption());
  else drawInfoLine();
}

void screenUpdate() {
  oled.clearDisplay();
  if (learning && !demoActive) drawLearning();
  else drawMain();
  oled.display();
}
