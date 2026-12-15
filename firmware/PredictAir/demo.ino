// Guided demo: 7 scenes with made-up readings, while the lights, window and buzzer work for real

const int SCENES = 7;
const char *sceneTitle[SCENES]   = {"CLEAN AIR", "PEOPLE IN", "PM RISING", "PREDICTION", "HUMIDITY", "ROOM EMPTY", "AIR CLEARS"};
const char *sceneCaption[SCENES] = {"Normal air, all calm", "Someone walks in", "Dust up: warning",
                                    "Bad in 5 min: act now", "Steam: humidity high", "Empty room: no alarm",
                                    "Back to normal"};
const int sceneSeconds[SCENES]   = {6, 6, 10, 10, 8, 8, 14};

int demoScene = 0;
unsigned long sceneStart = 0;

void demoStart() {
  demoActive = true;
  learning = false;
  basePm = 8;                      // the demo pretends the room's normal air is this
  baseTemp = 21;
  baseHumid = 50;
  demoScene = 0;
  sceneStart = seconds;
  logStep("Demo", "started (made-up readings, real outputs)");
  if (level != LEVEL_GOOD) changeLevel(LEVEL_GOOD);
  logScene();
}

void demoStop() {
  demoActive = false;
  logStep("Demo", "finished");
  startLearning();                 // learn the real room again
}

void logScene() {
  Serial.printf("  Scene %d/7  %-11s %s\n", demoScene + 1, sceneTitle[demoScene], sceneCaption[demoScene]);
}

void demoUpdate() {
  int t = seconds - sceneStart;
  if (t >= sceneSeconds[demoScene]) {
    demoScene++;
    sceneStart = seconds;
    t = 0;
    if (demoScene == SCENES) {
      demoStop();
      return;
    }
    logScene();
  }

  input.pm25 = 8;
  input.pmSoon = 8;
  input.temperature = 21;
  input.humidity = 50;
  input.occupied = true;

  if (demoScene == 0) input.occupied = false;
  if (demoScene == 2) {            // dust rises slowly: WARNING
    input.pm25 = 8 + min(t * 0.8, 7.0);
    input.pmSoon = input.pm25 + 3;
  }
  if (demoScene == 3) {            // the trend says it will be bad soon: ALERT now
    input.pm25 = 15 + min(t * 0.4, 4.0);
    input.pmSoon = input.pm25 + 10;
  }
  if (demoScene == 4) {            // shower steam
    input.pm25 = 11;
    input.pmSoon = 11;
    input.humidity = 66 + min(t, 1);
  }
  if (demoScene == 5) {            // still bad, but nobody to hear an alarm
    input.pm25 = 11;
    input.pmSoon = 11;
    input.humidity = 67;
    input.occupied = false;
  }
  if (demoScene == 6) input.humidity = 50 + max(11 - t * 1.2, 0.0);
}
