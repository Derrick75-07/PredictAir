// Outputs: status LEDs, servo window, buzzer, BOOT button

void outputsBegin() {
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_AMBER, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_LED_BOARD, OUTPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  allLedsOff();
  digitalWrite(PIN_LED_BOARD, LOW);

  // Channels 0 and 2 use different hardware timers, so the 50 Hz servo signal
  // cannot change the buzzer's 2 kHz tone (channels 0 and 1 would share a timer).
  ledcAttachChannel(PIN_SERVO, 50, 14, 0);
  if (BUZZER_PASSIVE) ledcAttachChannel(PIN_BUZZER, 2000, 8, 2);
  else pinMode(PIN_BUZZER, OUTPUT);
  buzzer(false);
  servoRelease();
}

void allLedsOff() {
  digitalWrite(PIN_LED_GREEN, LOW);
  digitalWrite(PIN_LED_AMBER, LOW);
  digitalWrite(PIN_LED_RED, LOW);
}

void setLeds(Level l) {
  digitalWrite(PIN_LED_GREEN, l == LEVEL_GOOD);
  digitalWrite(PIN_LED_AMBER, l == LEVEL_WARNING);
  digitalWrite(PIN_LED_RED,   l == LEVEL_ALERT);
}

// --- Servo window ----------------------------------------------------------------
// The window moves 1° every 15 ms, then the signal is switched off so the servo
// stops drawing current and cannot jitter.

void servoWrite(int angle) {
  unsigned long pulseUs = 500 + angle * 2000UL / 180;      // 0.5–2.5 ms pulse
  ledcWrite(PIN_SERVO, pulseUs * 16384UL / 20000UL);        // 14-bit duty at 50 Hz
}

void servoRelease() {
  ledcWrite(PIN_SERVO, 0);
  servoMoving = false;
}

void setWindow(int angle) {
  if (angle == windowTarget) return;
  windowTarget = angle;
  servoMoving = true;
  servoArrivedMs = 0;
}

const char *windowName() {
  if (windowAngle <= WINDOW_SHUT + 5) return "SHUT";
  if (windowAngle >= WINDOW_OPEN - 5) return "OPEN";
  return "HALF";
}

// --- Buzzer ----------------------------------------------------------------------

void buzzer(bool on) {
  buzzerOn = on;
  if (BUZZER_PASSIVE) ledcWrite(PIN_BUZZER, on ? 128 : 0);   // passive: 2 kHz tone
  else digitalWrite(PIN_BUZZER, on ? HIGH : LOW);            // active: steady on, it makes its own tone
}

void beep(int times) {
  buzzer(false);
  beepToggles = times * 2;
  beepToggleMs = millis() - 120;   // first beep starts straight away
}

// --- Runs every loop pass, never blocks --------------------------------------------

void outputsUpdate() {
  if (servoMoving && millis() - servoStepMs >= 15) {
    servoStepMs = millis();
    if (windowAngle < windowTarget) servoWrite(++windowAngle);
    else if (windowAngle > windowTarget) servoWrite(--windowAngle);
    else {
      if (servoArrivedMs == 0) servoArrivedMs = millis();
      if (millis() - servoArrivedMs > 400) servoRelease();
    }
  }

  if (beepToggles > 0 && millis() - beepToggleMs >= 120) {
    buzzer(!buzzerOn);
    beepToggles--;
    beepToggleMs = millis();
    if (beepToggles == 0) buzzer(false);
  }
}

// --- BOOT button: short press = demo on/off, hold 3 s = re-learn baseline -----------

void buttonUpdate() {
  bool pressed = digitalRead(PIN_BUTTON) == LOW;

  if (pressed) {
    if (buttonDownMs == 0) {
      buttonDownMs = millis();
      longPressHandled = false;
    }
    if (!longPressHandled && millis() - buttonDownMs >= LONG_PRESS_MS) {
      longPressHandled = true;
      if (demoActive) demoStop();
      startLearning();
      beep(2);
    }
    return;
  }

  if (buttonDownMs != 0) {
    unsigned long held = millis() - buttonDownMs;
    buttonDownMs = 0;
    if (!longPressHandled && held > 50 && held < 1500) {
      if (demoActive) demoStop();
      else demoStart();
    }
  }
}

// --- Start-up self-test --------------------------------------------------------------

void selfTest() {
  const char *names[] = {"GREEN LED", "AMBER LED", "RED LED"};
  const int pins[] = {PIN_LED_GREEN, PIN_LED_AMBER, PIN_LED_RED};

  for (int i = 0; i < 3; i++) {
    allLedsOff();
    digitalWrite(pins[i], HIGH);
    screenTest(i + 1, names[i]);
    delay(700);
  }
  allLedsOff();

  screenTest(4, "WINDOW");
  for (int a = WINDOW_SHUT; a <= WINDOW_OPEN; a++) { servoWrite(a); delay(10); }
  delay(250);
  for (int a = WINDOW_OPEN; a >= WINDOW_SHUT; a--) { servoWrite(a); delay(10); }
  delay(250);
  servoRelease();
  windowAngle = windowTarget = WINDOW_SHUT;

  screenTest(5, "BUZZER");
  buzzer(true);
  delay(400);
  buzzer(false);
  delay(500);
  logStep("Self-test", "LEDs, window and buzzer done");
}
