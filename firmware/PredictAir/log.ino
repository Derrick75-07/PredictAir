// Serial Monitor (115200 baud): start-up checklist, a table row every 5 s, and events

int rowCount = 0;
char timeBuffer[10];

void logBanner() {
  Serial.println();
  Serial.println("==========================================================================");
  Serial.println("  PredictAir  |  predictive air quality and smart ventilation");
  Serial.println("  BOOT button: short press = demo, hold 3 s = learn the room again");
  Serial.println("  TIME is the clock time once Wi-Fi is on, otherwise the time since start");
  Serial.println("==========================================================================");
}

// Prints "  Name ............ text"
void logStep(const char *name, const char *text) {
  Serial.printf("  %-12s .... %s\n", name, text);
}

void logEvent(const char *text) {
  Serial.printf("  %s  >> %s\n", timeText(), text);
}

const char *timeText() {
  struct tm now;
  if (getLocalTime(&now, 0)) strftime(timeBuffer, sizeof(timeBuffer), "%H:%M:%S", &now);
  else snprintf(timeBuffer, sizeof(timeBuffer), "%02lu:%02lu:%02lu", seconds / 3600, seconds / 60 % 60, seconds % 60);
  return timeBuffer;
}

void checkI2c() {
  char found[48] = "";
  for (int address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) {
      char one[6];
      snprintf(one, sizeof(one), "0x%02X ", address);
      strcat(found, one);
    }
  }
  logStep("I2C devices", found[0] ? found : "none: check SDA -> 21, SCL -> 22, GND");
  logStep("OLED", strstr(found, "0x3C") ? "OK" : "NOT FOUND: check VCC -> 3V3, GND, SDA -> 21, SCL -> 22");
  logStep("PM sensor", strstr(found, "0x33") ? "found, data in 10 s" : "NOT FOUND: check pins 2 to 5");
}

void printNumber(float value, int width, int decimals) {
  if (isnan(value)) Serial.printf("%*s", width, "--");
  else Serial.printf("%*.*f", width, decimals, value);
}

void logRow() {
  if (learning || demoActive || seconds % 5 != 0) return;
  if (rowCount % 20 == 0) {
    Serial.println();
    Serial.println("  TIME      LEVEL    VENT  PM2.5   SOON   TEMP  HUMID  ROOM    WINDOW  REASON");
    Serial.println("  --------  -------  ----  -----  -----  -----  -----  ------  ------  ------------");
  }
  rowCount++;
  Serial.printf("  %s  %-7s  %3d%%", timeText(), LEVEL_NAME[level], ventNeed);
  printNumber(input.pm25, 7, 1);
  printNumber(input.pmSoon, 7, 1);
  printNumber(input.temperature, 7, 1);
  printNumber(input.humidity, 6, 0);
  Serial.printf("%%  %-6s  %-6s  %s\n", input.occupied ? "people" : "empty", WINDOW_NAME[level], reason);
}
