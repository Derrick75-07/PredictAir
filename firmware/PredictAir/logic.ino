// Decision: how much ventilation is needed, and which level (GOOD / WARNING / ALERT)

const char *levelName(Level l) {
  if (l == LEVEL_ALERT)   return "ALERT";
  if (l == LEVEL_WARNING) return "WARNING";
  return "GOOD";
}

// How close a rise is to its ALERT limit, 0–100 %
int need(float rise, float alertRise) {
  if (isnan(rise) || rise <= 0) return 0;
  return min(100, (int)(rise / alertRise * 100));
}

float orDefault(float value, float fallback) {
  return isnan(value) ? fallback : value;
}

void decide() {
  if (isnan(basePm) && !isnan(input.pm25) && !demoActive) basePm = input.pm25;   // PM back after a fault
  float pmBase   = orDefault(basePm, 8);
  float tempBase = orDefault(baseTemp, 21);
  float rhBase   = orDefault(baseHumidity, 55);

  int pmNow      = need(input.pm25 - pmBase, PM_ALERT_RISE);
  int pmForecast = need(input.pmForecast - pmBase, PM_ALERT_RISE);
  int humidity   = need(input.humidity - rhBase, RH_ALERT_RISE);
  int temp       = need(input.temperature - tempBase, TEMP_ALERT_RISE);

  // The worst factor decides, and the reason is shown on screen
  ventNeed = pmNow;
  snprintf(reason, sizeof(reason), "PM2.5 +%.0f", input.pm25 - pmBase);
  if (pmForecast > ventNeed) {
    ventNeed = pmForecast;
    snprintf(reason, sizeof(reason), "PM2.5 in 5min +%.0f", input.pmForecast - pmBase);
  }
  if (humidity > ventNeed) {
    ventNeed = humidity;
    snprintf(reason, sizeof(reason), "Humidity +%.0f%%", input.humidity - rhBase);
  }
  if (temp > ventNeed) {
    ventNeed = temp;
    snprintf(reason, sizeof(reason), "Temperature +%.1fC", input.temperature - tempBase);
  }

  // Target level, with hysteresis so it does not flicker at the boundaries
  Level target = level;
  if (level == LEVEL_GOOD) {
    if (ventNeed >= ALERT_AT) target = LEVEL_ALERT;
    else if (ventNeed >= WARN_AT) target = LEVEL_WARNING;
  } else if (level == LEVEL_WARNING) {
    if (ventNeed >= ALERT_AT) target = LEVEL_ALERT;
    else if (ventNeed < WARN_EXIT) target = LEVEL_GOOD;
  } else {
    if (ventNeed < ALERT_EXIT) target = ventNeed >= WARN_EXIT ? LEVEL_WARNING : LEVEL_GOOD;
  }

  // A new level must be seen for a few seconds in a row before it is used
  if (target == pendingLevel) pendingSeconds++;
  else { pendingLevel = target; pendingSeconds = 1; }

  int confirmSeconds = demoActive ? 2 : CONFIRM_SECONDS;
  if (target != level && pendingSeconds >= confirmSeconds) {
    char text[64];
    snprintf(text, sizeof(text), "%s -> %s  (%s)", levelName(level), levelName(target), reason);
    logEvent(text);
    if (level == LEVEL_ALERT) beep(1);          // "all clear"
    if (target == LEVEL_ALERT) lastAlarmMs = 0;  // alarm straight away
    level = target;
  }

  if (level == LEVEL_GOOD && ventNeed < WARN_AT) strcpy(reason, "Air is normal");

  if (level == LEVEL_GOOD && !demoActive) {
    followBaseline(basePm, input.pm25);
    followBaseline(baseTemp, input.temperature);
    followBaseline(baseHumidity, input.humidity);
  }

  setLeds(level);
  setWindow(level == LEVEL_GOOD ? WINDOW_SHUT : level == LEVEL_WARNING ? WINDOW_HALF : WINDOW_OPEN);

  // Alarm only when someone is there to hear it. It repeats only while the air is
  // still at the ALERT limit, not while it is already getting better.
  bool someoneHere = input.occupied || input.motion;
  unsigned long repeatMs = demoActive ? DEMO_ALARM_REPEAT_MS : ALARM_REPEAT_MS;
  bool due = lastAlarmMs == 0 || (ventNeed >= ALERT_AT && millis() - lastAlarmMs >= repeatMs);
  if (level == LEVEL_ALERT && someoneHere && due) {
    beep(3);
    lastAlarmMs = millis();
    logEvent("ALARM: 3 beeps, someone is in the room");
  }
}
