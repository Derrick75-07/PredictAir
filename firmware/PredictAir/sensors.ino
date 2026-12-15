// Sensors: Panasonic SN-GCJA5 (PM), DHT11 (temperature/humidity), HC-SR501 (PIR), DS3231 (clock)

void sensorsBegin() {
  pinMode(PIN_PIR, INPUT_PULLDOWN);
  dht.begin();
  rtcReady = rtc.begin();
  if (rtcReady && rtc.lostPower()) rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  logStep("Clock", rtcReady ? timeText() : "not found (time shows --:--:--)");
}

float smooth(float oldValue, float newValue) {
  return isnan(oldValue) ? newValue : oldValue + SMOOTHING * (newValue - oldValue);
}

const char *timeText() {
  static char text[9] = "--:--:--";
  if (rtcReady) {
    DateTime t = rtc.now();
    snprintf(text, sizeof(text), "%02d:%02d:%02d", t.hour(), t.minute(), t.second());
  }
  return text;
}

// --- Panasonic SN-GCJA5 ------------------------------------------------------
// Registers 0x00 / 0x04 / 0x08 hold PM1.0 / PM2.5 / PM10 as 32-bit values (LSB first, x0.001 µg/m³).

uint32_t readUint32(const uint8_t *b) {
  return (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
}

void readPm() {
  static bool started = false;               // the sensor needs ~8 s after power-up
  if (!started && millis() < PM_STARTUP_MS) return;
  started = true;

  uint8_t data[12];
  Wire.beginTransmission(PM_ADDR);
  Wire.write(0x00);
  bool ok = Wire.endTransmission(false) == 0 && Wire.requestFrom(PM_ADDR, (uint8_t)12) == 12;
  if (ok) for (int i = 0; i < 12; i++) data[i] = Wire.read();

  uint32_t raw25 = ok ? readUint32(data + 4) : 0xFFFFFFFF;
  uint32_t raw10 = ok ? readUint32(data + 8) : 0xFFFFFFFF;
  if (raw25 == 0xFFFFFFFF || raw10 == 0xFFFFFFFF || raw25 > 2000000) {   // bad read
    pmReady = false;
    if (++pmFails >= 5) live.pm25 = live.pm10 = NAN;   // sensor gone: show "--", not an old value
    if (pmFails % 30 == 5) resetI2C();                 // try a bus reset, then every 30 s
    return;
  }
  pmFails = 0;
  static unsigned long lastHealthMs = 0;
  if (lastHealthMs == 0 || millis() - lastHealthMs >= 10000) {   // check the fan and laser every 10 s
    lastHealthMs = millis();
    checkPmHealth();
  }

  // With the fan stopped the sensor reads 0, and just after it restarts the numbers climb
  // for a while. Neither is real air, so PM is ignored until the fan has run for 20 s.
  if (!pmHealthy || millis() - pmHealthySinceMs < PM_SETTLE_MS) {
    pmReady = false;
    live.pm25 = live.pm10 = NAN;
    return;
  }
  pmReady = true;
  live.pm25 = smooth(live.pm25, raw25 / 1000.0);
  live.pm10 = smooth(live.pm10, raw10 / 1000.0);
}

// Status register 0x26 holds 2 bits each for the sensor, photodiode, laser and fan.
// Photodiode and laser: 2 or 3 = fault. Fan: 2 = calibrating, 3 = not running properly.
void checkPmHealth() {
  Wire.beginTransmission(PM_ADDR);
  Wire.write(0x26);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom(PM_ADDR, (uint8_t)1) != 1) return;
  uint8_t status = Wire.read();

  const char *parts[] = {"detector", "laser", "fan"};   // bits 5-4, 3-2, 1-0
  char text[80] = "";
  for (int i = 0; i < 3; i++) {
    int value = (status >> (4 - 2 * i)) & 3;
    if (value == 3 || (value == 2 && i < 2)) {
      strcat(text, text[0] ? ", " : "FAULT: ");
      strcat(text, parts[i]);
    }
  }
  bool wasHealthy = pmHealthy;
  pmHealthy = text[0] == 0;
  if (pmHealthy && !wasHealthy) {                       // fan back: old values and trend are not real
    pmHealthySinceMs = millis();
    if (!demoActive) clearHistory();
    basePm = NAN;
  }
  if (pmHealthy) strcpy(text, "OK (fan, laser and detector working)");
  else if ((status & 3) == 3) strcat(text, " (fan not running properly: check 5 V on pin 5)");

  static char lastText[80] = "";
  if (strcmp(text, lastText) == 0) return;             // only report changes
  strcpy(lastText, text);
  logStep("PM sensor", text);
}

void resetI2C() {
  logEvent("PM sensor not answering, I2C bus reset");
  Wire.end();
  delay(10);
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(100000);
  Wire.setTimeOut(50);
}

// --- DHT11 -------------------------------------------------------------------

void readDht() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t) || h <= 0 || h > 100 || t < -10 || t > 60) {
    if (++dhtFails >= 3) dhtReady = false;   // keep the last value for two missed reads
    return;
  }
  dhtFails = 0;
  dhtReady = true;
  live.temperature = smooth(live.temperature, t);
  live.humidity = smooth(live.humidity, h);
}

// --- PIR ---------------------------------------------------------------------

void readPir() {
  bool motion = digitalRead(PIN_PIR) == HIGH;
  digitalWrite(PIN_LED_BOARD, motion);
  static bool warmedUp = false;             // HC-SR501 gives false triggers while warming up
  if (!warmedUp && millis() < PIR_WARMUP_MS) return;
  warmedUp = true;

  live.motion = motion;
  if (motion) lastMotionMs = millis();
  live.occupied = lastMotionMs > 0 && millis() - lastMotionMs < OCCUPIED_HOLD_MS;
}

// --- History + 5-minute forecast ------------------------------------------------

void addToHistory(float value) {
  if (isnan(value)) return;
  if (historyCount < HISTORY_LEN) {
    pmHistory[historyCount++] = value;
  } else {
    for (int i = 1; i < HISTORY_LEN; i++) pmHistory[i - 1] = pmHistory[i];
    pmHistory[HISTORY_LEN - 1] = value;
  }
}

void clearHistory() {
  historyCount = 0;
}

// Fits a straight line through the last minute of PM2.5 and extends it 5 minutes (300 s).
float forecastPm() {
  if (!pmReady) return NAN;
  if (historyCount < 20) return live.pm25;

  float sumX = 0, sumY = 0, sumXY = 0, sumXX = 0;
  int n = historyCount;
  for (int i = 0; i < n; i++) {
    sumX += i;
    sumY += pmHistory[i];
    sumXY += i * pmHistory[i];
    sumXX += i * i;
  }
  float slope = (n * sumXY - sumX * sumY) / (n * sumXX - sumX * sumX);   // µg/m³ per second
  slope -= FORECAST_MIN_SLOPE;               // ignore tiny trends (noise) without a sudden jump
  if (slope <= 0) return live.pm25;          // flat or falling

  float forecast = live.pm25 + slope * 300;
  return min(forecast, live.pm25 + 30);                                  // cap wild guesses
}

// --- Learning the room baseline --------------------------------------------------

void startLearning() {
  learning = true;
  learnStartMs = millis();
  sumPm = sumTemp = sumHumidity = 0;
  countPm = countDht = 0;
  level = pendingLevel = LEVEL_GOOD;
  pendingSeconds = 0;
  ventNeed = 0;
  strcpy(reason, "Air is normal");
  setWindow(WINDOW_SHUT);
  logStep("Learning", "measuring normal air in this room for 30 s...");
}

void learnUpdate() {
  setLeds(LEVEL_GOOD);
  if (pmReady)  { sumPm += live.pm25; countPm++; }
  if (dhtReady) { sumTemp += live.temperature; sumHumidity += live.humidity; countDht++; }

  if (millis() - learnStartMs < LEARN_MS) return;
  basePm       = countPm  ? sumPm / countPm : NAN;
  baseTemp     = countDht ? sumTemp / countDht : NAN;
  baseHumidity = countDht ? sumHumidity / countDht : NAN;
  learning = false;
  char pm[24] = "PM2.5 later";                 // PM not ready yet: set from its first good reading
  if (!isnan(basePm)) snprintf(pm, sizeof(pm), "PM2.5 %.1f ug/m3", basePm);
  char text[80];
  snprintf(text, sizeof(text), "%s | %.1f C | %.0f %% humidity", pm, baseTemp, baseHumidity);
  logStep("Normal air", text);
}

// While the air is GOOD the baseline slowly follows the room, so slow changes
// (evening cooling, sensors warming up) never cause an alarm. Fast changes still do.
void followBaseline(float &base, float value) {
  if (isnan(value)) return;
  if (isnan(base)) base = value;
  else base += (value - base) / BASELINE_FOLLOW_S;
}

int learnProgress() {
  return constrain((int)((millis() - learnStartMs) * 100 / LEARN_MS), 0, 100);
}
