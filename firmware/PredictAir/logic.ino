// Decisions: how much fresh air the room needs, the level, and the alarm

int pendingSeconds = 0;
unsigned long lastAlarm = 0;

// How far a reading is above normal, as a percentage of its ALERT limit (0-100)
int percent(float rise, float alertRise) {
  if (isnan(rise) || rise <= 0) return 0;
  return min(100, (int)(rise * 100 / alertRise));
}

int levelFor(int need) {
  if (need >= 100) return LEVEL_ALERT;
  if (need >= 50) return LEVEL_WARNING;
  return LEVEL_GOOD;
}

void decide() {
  if (isnan(basePm)) basePm = input.pm25;          // sensors that started late
  if (isnan(baseTemp)) baseTemp = input.temperature;
  if (isnan(baseHumid)) baseHumid = input.humidity;

  int pmNeed = percent(input.pm25 - basePm, PM_ALERT_RISE);
  int soonNeed = percent(input.pmSoon - basePm, PM_ALERT_RISE);
  int humidNeed = percent(input.humidity - baseHumid, HUMID_ALERT_RISE);
  int tempNeed = percent(input.temperature - baseTemp, TEMP_ALERT_RISE);
  if (pmNeed < 50) soonNeed = min(soonNeed, 99);   // a forecast alone can only give WARNING

  // The biggest need wins and becomes the reason
  ventNeed = 0;
  strcpy(reason, "Air is clearing");
  if (pmNeed > ventNeed)    { ventNeed = pmNeed;    strcpy(reason, "Dusty air"); }
  if (soonNeed > ventNeed)  { ventNeed = soonNeed;  strcpy(reason, "Dust rising"); }
  if (humidNeed > ventNeed) { ventNeed = humidNeed; strcpy(reason, "Humid air"); }
  if (tempNeed > ventNeed)  { ventNeed = tempNeed;  strcpy(reason, "Warm air"); }
  soonLevel = levelFor(max(soonNeed, max(humidNeed, tempNeed)));

  // The level moves one step at a time (GOOD -> WARNING -> ALERT, and back the same way).
  // Going up has to last 3 s, going down 10 s, so short spikes never move the window.
  int target = levelFor(ventNeed);
  if (target == level) pendingSeconds = 0;
  else pendingSeconds++;
  int wait = target > level ? 3 : 10;
  if (pendingSeconds >= wait) changeLevel(target > level ? level + 1 : level - 1);

  if (level == LEVEL_GOOD && ventNeed < 50) strcpy(reason, "Air is fresh");
  if (level == LEVEL_GOOD && !demoActive) followRoom();
  soundAlarm();
}

void changeLevel(int newLevel) {
  char text[48];
  snprintf(text, sizeof(text), "%s -> %s  (%s)", LEVEL_NAME[level], LEVEL_NAME[newLevel], reason);
  logEvent(text);
  if (level == LEVEL_ALERT) {      // leaving ALERT: one "all clear" beep
    beep(1);
    lastAlarm = 0;
  }
  level = newLevel;
  pendingSeconds = 0;
  setLeds(level);
  setWindow(WINDOW_ANGLE[level]);
}

// Three beeps when ALERT starts, repeated while the air is still that bad,
// but only when someone is in the room to hear it
void soundAlarm() {
  if (level != LEVEL_ALERT || !input.occupied) return;
  unsigned long repeat = demoActive ? 10 : ALARM_REPEAT_S;
  if (lastAlarm == 0 || (ventNeed >= 100 && seconds - lastAlarm >= repeat)) {
    beep(3);
    lastAlarm = seconds;
    logEvent("ALARM: 3 beeps, someone is in the room");
  }
}
