// Serial Monitor output (115200 baud): a readable table, or CSV when LOG_CSV is 1

int logSeconds = 0, logRows = 0;

void logBanner() {
  Serial.println();
  Serial.println("=========================================================================");
  Serial.println("  PredictAir  |  predictive air quality and smart ventilation");
  Serial.println("  BOOT button: short press = guided demo, hold 3 s = re-learn the room");
  Serial.println("  Units: PM in ug/m3, temperature in C, humidity in %");
  Serial.println("=========================================================================");
}

void logI2cDevices() {
  char text[64] = "";
  for (uint8_t address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) snprintf(text + strlen(text), sizeof(text) - strlen(text), "0x%02X ", address);
  }
  logStep("I2C devices", text[0] ? text : "none found: check SDA->21, SCL->22 and GND");

  if (!oledFound) logStep("OLED", "NOT FOUND: check VCC->3V3, GND->GND, SDA->21, SCL->22");
  else logStep("OLED", oledAddress == 0x3C ? "OK at 0x3C" : "OK at 0x3D");
}

// Prints "  Name ............ text"
void logStep(const char *name, const char *text) {
  Serial.printf("  %s ", name);
  for (int i = strlen(name); i < 16; i++) Serial.print('.');
  Serial.printf(" %s\n", text);
}

void logEvent(const char *text) {
  Serial.printf("  %s  >> %s\n", timeText(), text);
}

void logRestartTable() {
  logRows = 0;
  logSeconds = 0;
}

void printValue(float value, int width, int decimals, const char *unit) {
  char text[16];
  if (isnan(value)) snprintf(text, sizeof(text), "--%s", unit);
  else snprintf(text, sizeof(text), "%.*f%s", decimals, value, unit);
  Serial.printf("%*s", width, text);
}

void logHeader() {
  Serial.println();
  Serial.println("  TIME      LEVEL    VENT  PM2.5  IN 5 MIN  PM10   TEMP  HUMID  ROOM    WINDOW  REASON");
  Serial.println("  --------  -------  ----  -----  --------  ----  -----  -----  ------  ------  ---------------");
}

void logLine() {
  if (demoActive || learning || ++logSeconds < 5) return;   // one line every 5 seconds
  logSeconds = 0;

  if (LOG_CSV) {
    if (logRows++ == 0) Serial.println("time,level,vent_pct,pm25,pm25_forecast,pm10,temp_c,humidity_pct,occupied,window_deg,reason");
    Serial.printf("%s,%s,%d,%.1f,%.1f,%.1f,%.1f,%.0f,%d,%d,%s\n",
                  timeText(), levelName(level), ventNeed, input.pm25, input.pmForecast, input.pm10,
                  input.temperature, input.humidity, input.occupied, windowAngle, reason);
    return;
  }

  if (logRows++ % 20 == 0) logHeader();                     // repeat the header every 20 rows
  Serial.printf("  %s  %-7s  %3d%%", timeText(), levelName(level), ventNeed);
  printValue(input.pm25, 7, 1, "");
  printValue(input.pmForecast, 10, 1, "");
  printValue(input.pm10, 6, 0, "");
  printValue(input.temperature, 7, 1, "C");
  printValue(input.humidity, 7, 0, "%");
  Serial.printf("  %-6s  %-6s  %s\n", input.occupied ? "people" : "empty", windowName(), reason);
}
