// PredictAir - Step 7: outputs test (status LEDs, servo window, buzzer)
// Board: DOIT ESP32 DevKit V1 · Library: Adafruit SSD1306 · Wiring: docs/wiring.md
// Cycles GOOD -> WARNING -> ALERT every 4 s so each output can be checked by eye and ear.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

const int PIN_LED_GREEN = 16;
const int PIN_LED_AMBER = 17;
const int PIN_LED_RED   = 18;
const int PIN_SERVO     = 13;
const int PIN_BUZZER    = 25;

struct State {
  const char *name;
  int led;
  int angle;
  int beeps;
};

const State states[] = {
  {"GOOD",    PIN_LED_GREEN, 0,  0},
  {"WARNING", PIN_LED_AMBER, 45, 1},
  {"ALERT",   PIN_LED_RED,   90, 3},
};

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
int current = 0;
int angle = 0;

void servoWrite(int a) {
  unsigned long pulseUs = 500 + a * 2000UL / 180;      // 0.5-2.5 ms pulse
  ledcWrite(PIN_SERVO, pulseUs * 16384UL / 20000UL);    // 14-bit duty at 50 Hz
}

void moveWindow(int target) {
  while (angle != target) {
    angle += angle < target ? 1 : -1;
    servoWrite(angle);
    delay(15);
  }
  delay(300);
  ledcWrite(PIN_SERVO, 0);                              // release: no jitter, less current
}

void beep(int times) {
  for (int i = 0; i < times; i++) {
    ledcWrite(PIN_BUZZER, 128);
    delay(120);
    ledcWrite(PIN_BUZZER, 0);
    delay(120);
  }
}

void show(const State &s) {
  oled.clearDisplay();
  oled.setTextSize(2);
  oled.setCursor(0, 0);
  oled.print(s.name);
  oled.setTextSize(1);
  oled.setCursor(0, 24);
  oled.printf("Window: %d deg", s.angle);
  oled.setCursor(0, 36);
  oled.printf("Beeps:  %d", s.beeps);
  oled.setCursor(0, 56);
  oled.print("Step 7: outputs test");
  oled.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_AMBER, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);

  // Channels 0 and 2 use different timers, so the servo's 50 Hz cannot change the buzzer's 2 kHz
  ledcAttachChannel(PIN_SERVO, 50, 14, 0);
  ledcAttachChannel(PIN_BUZZER, 2000, 8, 2);
  ledcWrite(PIN_BUZZER, 0);

  Wire.begin(21, 22);
  oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  oled.setTextColor(SSD1306_WHITE);
  Serial.println("PredictAir Step 7: outputs test");
}

void loop() {
  const State &s = states[current];
  Serial.printf("%s: LED on GPIO%d, window %d deg, %d beep(s)\n", s.name, s.led, s.angle, s.beeps);

  digitalWrite(PIN_LED_GREEN, s.led == PIN_LED_GREEN);
  digitalWrite(PIN_LED_AMBER, s.led == PIN_LED_AMBER);
  digitalWrite(PIN_LED_RED, s.led == PIN_LED_RED);
  show(s);
  moveWindow(s.angle);
  beep(s.beeps);

  delay(4000);
  current = (current + 1) % 3;
}
