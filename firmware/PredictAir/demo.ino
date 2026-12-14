// Guided demo: a scripted story that shows every feature in about 70 seconds.
// Sensor values are simulated relative to the learned baseline; outputs are real.

struct Scene {
  const char *title;
  const char *caption;
  int seconds;
};

const Scene scenes[] = {
  {"CLEAN AIR",   "Normal air, all calm",  6},
  {"PEOPLE IN",   "PIR detects people",    6},
  {"PM RISING",   "PM2.5 up: warning",    10},
  {"PREDICTION",  "Bad in 5 min: act now", 10},
  {"HUMIDITY",    "Steam: humidity high",  8},
  {"ROOM EMPTY",  "Empty room: no alarm",  8},
  {"AIR CLEARS",  "Back to normal",       14},
};
const int SCENE_COUNT = sizeof(scenes) / sizeof(scenes[0]);

void demoStart() {
  demoActive = true;
  demoScene = 0;
  demoSceneMs = millis();
  level = pendingLevel = LEVEL_GOOD;
  pendingSeconds = 0;
  lastAlarmMs = 0;
  clearHistory();
  Serial.println("\n=== DEMO START ===");
  Serial.printf("Scene 1/%d %s: %s\n", SCENE_COUNT, scenes[0].title, scenes[0].caption);
}

void demoStop() {
  demoActive = false;
  level = pendingLevel = LEVEL_GOOD;
  pendingSeconds = 0;
  clearHistory();
  Serial.println("=== DEMO END: back to live readings ===\n");
  if (learning) startLearning();   // demo interrupted learning: start it again
}

int demoSceneCount()      { return SCENE_COUNT; }
const char *demoCaption() { return scenes[demoScene].caption; }

void demoUpdate() {
  float t = (millis() - demoSceneMs) / 1000.0;
  if (t >= scenes[demoScene].seconds) {
    demoScene++;
    demoSceneMs = millis();
    t = 0;
    if (demoScene >= SCENE_COUNT) {
      demoStop();
      input = live;
      return;
    }
    Serial.printf("Scene %d/%d %s: %s\n", demoScene + 1, SCENE_COUNT, scenes[demoScene].title, scenes[demoScene].caption);
  }

  float pm = orDefault(basePm, 8);
  float rh = orDefault(baseHumidity, 55);
  float temp = orDefault(baseTemp, 21);

  input.pm25 = pm;
  input.pmForecast = pm;
  input.pm10 = pm * 1.3;
  input.humidity = rh;
  input.temperature = temp;
  input.occupied = true;
  input.motion = false;

  switch (demoScene) {
    case 0:   // clean air, nobody home
      input.occupied = false;
      break;
    case 1:   // people walk in
      input.motion = t < 2;
      break;
    case 2:   // PM2.5 climbs to +7: WARNING, window half open
      input.pm25 = pm + min(t * 0.8f, 7.0f);
      input.pmForecast = input.pm25 + 3;
      break;
    case 3:   // still below the limit now, but the forecast crosses it: ALERT early
      input.pm25 = pm + 7 + min(t * 0.4f, 4.0f);
      input.pmForecast = input.pm25 + 10;
      break;
    case 4:   // shower steam: humidity +14 %
      input.pm25 = pm + 3;
      input.pmForecast = input.pm25;
      input.humidity = rh + 13 + min(t, 1.0f);
      break;
    case 5:   // everyone leaves: still ALERT, but the buzzer stays quiet
      input.occupied = false;
      input.pm25 = pm + 3;
      input.pmForecast = input.pm25;
      input.humidity = rh + 14;
      break;
    case 6:   // air clears: ALERT -> WARNING -> GOOD
      input.humidity = rh + max(14.0f - t * 1.6f, 0.0f);
      break;
  }
}
