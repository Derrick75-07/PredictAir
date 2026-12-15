// Outputs: status lights, servo window, buzzer, BOOT button

int windowAngle = 0;
unsigned long buttonDownMs = 0;
bool buttonHandled = false;

void outputsBegin() {
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_AMBER, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_PIR, INPUT_PULLDOWN);   // a loose wire reads "no motion"
  pinMode(PIN_BUTTON, INPUT_PULLUP);

  // Channels 0 and 2 use different timers, so the servo's 50 Hz cannot change the buzzer tone
  ledcAttachChannel(PIN_SERVO, 50, 14, 0);
  if (BUZZER_PASSIVE) ledcAttachChannel(PIN_BUZZER, 2000, 8, 2);
  else pinMode(PIN_BUZZER, OUTPUT);
  buzzer(false);
  setLeds(LEVEL_GOOD);
}

void setLeds(int lvl) {
  digitalWrite(PIN_LED_GREEN, lvl == LEVEL_GOOD);
  digitalWrite(PIN_LED_AMBER, lvl == LEVEL_WARNING);
  digitalWrite(PIN_LED_RED, lvl == LEVEL_ALERT);
}

// Moves the window slowly, then turns the servo signal off so it stays quiet and cool
void setWindow(int angle) {
  if (angle == windowAngle) return;
  while (windowAngle != angle) {
    if (windowAngle < angle) windowAngle++;
    else windowAngle--;
    int pulseUs = 500 + windowAngle * 2000 / 180;      // 0.5-2.5 ms pulse every 20 ms
    ledcWrite(PIN_SERVO, pulseUs * 16384 / 20000);
    delay(10);
  }
  delay(300);
  ledcWrite(PIN_SERVO, 0);
}

void buzzer(bool on) {
  if (BUZZER_PASSIVE) ledcWrite(PIN_BUZZER, on ? 128 : 0);   // passive: 2 kHz tone
  else digitalWrite(PIN_BUZZER, on);                         // active: makes its own tone
}

void beep(int times) {
  for (int i = 0; i < times; i++) {
    buzzer(true);
    delay(150);
    buzzer(false);
    delay(150);
  }
}

// Short press: start or stop the demo. Hold 3 s: learn the room again.
void checkButton() {
  bool pressed = digitalRead(PIN_BUTTON) == LOW;
  if (pressed && buttonDownMs == 0) buttonDownMs = millis();

  if (pressed && !buttonHandled && millis() - buttonDownMs > 3000) {
    buttonHandled = true;
    demoActive = false;
    beep(2);
    startLearning();
  }
  if (!pressed && buttonDownMs > 0) {
    if (!buttonHandled && millis() - buttonDownMs > 50) {   // ignore contact bounce
      if (demoActive) demoStop();
      else demoStart();
    }
    buttonDownMs = 0;
    buttonHandled = false;
  }
}

void selfTest() {
  showMessage("SELF-TEST", "lights");
  for (int lvl = LEVEL_GOOD; lvl <= LEVEL_ALERT; lvl++) {
    setLeds(lvl);
    delay(400);
  }
  setLeds(LEVEL_GOOD);
  showMessage("SELF-TEST", "window");
  setWindow(90);
  setWindow(0);
  showMessage("SELF-TEST", "buzzer");
  beep(1);
  logStep("Self-test", "lights, window and buzzer done");
}
