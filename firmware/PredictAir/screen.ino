// OLED screen: a face that shows the air at a glance, plus three readings
// The top 16 pixel rows are yellow on two-colour OLEDs, so the level sits there.

void centerText(const char *text, int y, int size) {
  oled.setTextSize(size);
  oled.setCursor((128 - strlen(text) * 6 * size) / 2, y);
  oled.print(text);
}

void showSplash() {
  oled.cp437(true);                // allows the degree sign
  oled.setTextColor(SSD1306_WHITE);
  oled.clearDisplay();
  centerText("PredictAir", 18, 2);
  centerText("smart air + window", 44, 1);
  oled.display();
  delay(1500);
}

void showMessage(const char *title, const char *text) {
  oled.clearDisplay();
  centerText(title, 0, 2);
  centerText(text, 36, 1);
  oled.display();
}

// Happy for GOOD, straight mouth for WARNING, X eyes and open mouth for ALERT
void drawFace(int mood) {
  oled.drawCircle(20, 38, 16, SSD1306_WHITE);
  if (mood == LEVEL_ALERT) {
    oled.drawLine(12, 30, 16, 34, SSD1306_WHITE);
    oled.drawLine(12, 34, 16, 30, SSD1306_WHITE);
    oled.drawLine(24, 30, 28, 34, SSD1306_WHITE);
    oled.drawLine(24, 34, 28, 30, SSD1306_WHITE);
    oled.drawCircle(20, 45, 3, SSD1306_WHITE);
    return;
  }
  oled.fillCircle(14, 32, 2, SSD1306_WHITE);
  oled.fillCircle(26, 32, 2, SSD1306_WHITE);
  if (mood == LEVEL_GOOD) {
    oled.drawLine(12, 41, 16, 45, SSD1306_WHITE);
    oled.drawLine(16, 45, 24, 45, SSD1306_WHITE);
    oled.drawLine(24, 45, 28, 41, SSD1306_WHITE);
  } else {
    oled.drawLine(13, 44, 27, 44, SSD1306_WHITE);
  }
}

void drawPerson(int x, int y) {
  oled.fillCircle(x + 4, y + 2, 2, SSD1306_WHITE);
  oled.fillRect(x + 1, y + 6, 7, 6, SSD1306_WHITE);
}

void drawWifi(int x, int y) {
  for (int i = 0; i < 4; i++) oled.fillRect(x + i * 3, y + 9 - i * 3, 2, i * 3 + 3, SSD1306_WHITE);
}

// Label on the left, value lined up on the right edge
void drawReading(int y, const char *label, float value, int decimals, const char *unit) {
  char text[12] = "--";
  if (!isnan(value)) snprintf(text, sizeof(text), "%.*f%s", decimals, value, unit);
  oled.setTextSize(1);
  oled.setCursor(44, y);
  oled.print(label);
  oled.setCursor(128 - strlen(text) * 6, y);
  oled.print(text);
}

void showScreen() {
  oled.clearDisplay();
  if (learning) {
    showLearning();
    return;
  }

  oled.setTextSize(2);
  oled.setCursor(0, 0);
  oled.print(LEVEL_NAME[level]);
  oled.setTextSize(1);
  if (demoActive) {
    oled.setCursor(104, 4);
    oled.print("DEMO");
  } else {
    if (input.occupied) drawPerson(118, 2);
    if (cloudOnline()) drawWifi(103, 3);
  }

  drawFace(level);
  drawReading(19, "PM2.5", input.pm25, 0, "");
  drawReading(30, "Temp", input.temperature, 1, "\xF8" "C");
  drawReading(41, "Humid", input.humidity, 0, "%");

  if (demoActive) {                // demo: what the scene shows, in a white bar
    oled.fillRect(0, 56, 128, 8, SSD1306_WHITE);
    oled.setTextColor(SSD1306_BLACK);
    centerText(sceneCaption[demoScene], 56, 1);
    oled.setTextColor(SSD1306_WHITE);
  } else {                         // otherwise the window, the forecast and the website take turns
    int turn = seconds / 3 % 3;
    if (turn == 2 && webAddress() != "") {
      oled.setCursor(0, 56);
      oled.print("Web " + webAddress());   // the website address
    } else if (turn == 1) {
      oled.setCursor(44, 55);
      oled.printf("Soon: %s", LEVEL_NAME[soonLevel]);
    } else {
      oled.setCursor(44, 55);
      oled.printf("Window %s", WINDOW_NAME[level]);
    }
  }
  oled.display();
}

void showLearning() {
  centerText("HELLO!", 0, 2);
  centerText("Learning the normal", 22, 1);
  centerText("air in this room", 32, 1);
  oled.drawRect(14, 44, 100, 7, SSD1306_WHITE);
  oled.fillRect(14, 44, learnPercent(), 7, SSD1306_WHITE);
  centerText("BOOT = demo", 56, 1);
  oled.display();
}
