// Sensors: PM2.5 (SN-GCJA5), temperature and humidity (DHT11), motion (PIR)

float pmHistory[60];               // PM2.5 of the last 60 seconds, oldest first
int historyCount = 0;
int pmFails = 0, dhtFails = 0, pmBadChecks = 0;
bool pmChecked = false, pmHealthy = true;
unsigned long pmOkSince = 0;       // when the PM fan started running again
unsigned long lastMotion = 0, pirHighSince = 0;
bool motionSeen = false;

float smooth(float oldValue, float newValue) {
  if (isnan(oldValue)) return newValue;
  return oldValue + 0.3 * (newValue - oldValue);
}

bool readPmBytes(int reg, uint8_t *data, int count) {
  Wire.beginTransmission(PM_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)PM_ADDR, (uint8_t)count) != count) return false;
  for (int i = 0; i < count; i++) data[i] = Wire.read();
  return true;
}

float pmValue(uint8_t *b) {        // 4 bytes, lowest first, in 0.001 ug/m3
  return (b[0] + b[1] * 256UL + b[2] * 65536UL + b[3] * 16777216UL) / 1000.0;
}

void readPm() {
  if (seconds < 10) return;        // the sensor needs about 8 s after power-up
  uint8_t data[12];
  if (!readPmBytes(0x00, data, 12) || pmValue(data + 4) > 2000) {   // no answer or a bad read
    pmFails++;
    if (pmFails >= 5) live.pm25 = live.pm10 = live.pmSoon = NAN;
    return;
  }
  pmFails = 0;
  if (seconds % 10 == 0) checkPmHealth();

  // A stopped fan reads 0, and a restarting fan reads too high for a while: ignore both
  if (!pmHealthy || (pmOkSince > 0 && seconds - pmOkSince < 20)) {
    live.pm25 = live.pm10 = live.pmSoon = NAN;
    return;
  }
  live.pm25 = smooth(live.pm25, pmValue(data + 4));
  live.pm10 = smooth(live.pm10, pmValue(data + 8));

  // Keep the last 60 seconds
  if (historyCount == 60) {
    for (int i = 0; i < 59; i++) pmHistory[i] = pmHistory[i + 1];
    historyCount = 59;
  }
  pmHistory[historyCount] = live.pm25;
  historyCount++;

  // In 5 minutes: the change over the last minute, continued for 5 more minutes.
  // Only while it is still rising (higher than 10 s ago), and not for tiny changes.
  float change = live.pm25 - pmHistory[0];
  if (historyCount < 60 || change < 2 || live.pm25 < pmHistory[49]) live.pmSoon = live.pm25;
  else live.pmSoon = live.pm25 + change * 5;
}

// Status register 0x26: fan in bits 1-0 (3 = not running properly),
// laser in bits 3-2 and detector in bits 5-4 (2 or 3 = fault)
void checkPmHealth() {
  uint8_t status;
  if (!readPmBytes(0x26, &status, 1)) return;
  bool healthy = (status & 3) != 3 && ((status >> 2) & 3) < 2 && ((status >> 4) & 3) < 2;
  if (healthy) pmBadChecks = 0;
  else pmBadChecks++;
  if (!healthy && pmBadChecks < 2) return;         // one bad check in a row is only a hiccup
  if (pmChecked && healthy == pmHealthy) return;   // only act on changes

  if (pmChecked && healthy) {      // fan running again: wait 20 s and start fresh
    pmOkSince = seconds;
    historyCount = 0;
    basePm = NAN;
  }
  pmChecked = true;
  pmHealthy = healthy;
  if (healthy) logStep("PM sensor", "OK (fan and laser working)");
  else logStep("PM sensor", "FAULT: fan not running properly, check 5 V on pin 5");
}

void readDht() {
  if (seconds % 2 != 0) return;    // the DHT11 can only be read every 2 seconds
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) {
    dhtFails++;
    if (dhtFails >= 3) live.humidity = live.temperature = NAN;
    return;
  }
  dhtFails = 0;
  live.humidity = smooth(live.humidity, h);
  live.temperature = smooth(live.temperature, t);
}

// Motion only counts when the PIR stays HIGH for over 1 s, so short glitches are ignored
void readPir() {
  if (seconds < PIR_WARMUP_S) return;
  if (digitalRead(PIN_PIR) == LOW) pirHighSince = 0;
  else if (pirHighSince == 0) pirHighSince = millis();
  else if (millis() - pirHighSince > 1000) {
    lastMotion = seconds;
    motionSeen = true;
  }
  bool occupied = motionSeen && seconds - lastMotion < OCCUPIED_S;
  if (occupied != live.occupied && !demoActive) logEvent(occupied ? "Room: someone came in" : "Room: empty for 1 minute");
  live.occupied = occupied;
}

// --- Learning the room's normal air ------------------------------------------------

float sumPm, sumTemp, sumHumid;
int countPm, countDht;
unsigned long learnStart = 0;

void startLearning() {
  learning = true;
  learnStart = seconds;
  sumPm = sumTemp = sumHumid = 0;
  countPm = countDht = 0;
  level = LEVEL_GOOD;
  ventNeed = 0;
  strcpy(reason, "Air is fresh");
  setLeds(LEVEL_GOOD);
  setWindow(WINDOW_ANGLE[LEVEL_GOOD]);
  logStep("Learning", "measuring the normal air in this room for 30 s...");
}

void learnUpdate() {
  if (!isnan(input.pm25)) {
    sumPm += input.pm25;
    countPm++;
  }
  if (!isnan(input.temperature)) {
    sumTemp += input.temperature;
    sumHumid += input.humidity;
    countDht++;
  }
  if (seconds - learnStart < LEARN_S) return;

  learning = false;
  basePm = countPm > 0 ? sumPm / countPm : NAN;     // NAN: set later from the first reading
  baseTemp = countDht > 0 ? sumTemp / countDht : NAN;
  baseHumid = countDht > 0 ? sumHumid / countDht : NAN;

  char text[64];
  snprintf(text, sizeof(text), "PM2.5 %.1f | %.1f C | %.0f %% humidity", basePm, baseTemp, baseHumid);
  if (isnan(basePm)) snprintf(text, sizeof(text), "PM2.5 later | %.1f C | %.0f %% humidity", baseTemp, baseHumid);
  logStep("Normal air", text);
}

int learnPercent() {
  return (seconds - learnStart) * 100 / LEARN_S;
}

// While the air is GOOD the normal values slowly follow the room (about 5 minutes),
// so slow changes like the evening cooling down never cause an alarm
void followRoom() {
  if (!isnan(input.pm25)) basePm += (input.pm25 - basePm) / 300;
  if (!isnan(input.temperature)) baseTemp += (input.temperature - baseTemp) / 300;
  if (!isnan(input.humidity)) baseHumid += (input.humidity - baseHumid) / 300;
}
