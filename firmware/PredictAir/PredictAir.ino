/*
  PredictAir - predictive indoor air quality monitoring and smart ventilation
  Board: DOIT ESP32 DevKit V1 · Settings: config.h · Wiring: docs/wiring.md
  BOOT button: short press = guided demo, hold 3 s = learn the room again
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include "config.h"

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
DHT dht(PIN_DHT, DHT11);

struct Reading {
  float pm25, pm10, pmSoon, temperature, humidity;
  bool occupied;
};

Reading live = {NAN, NAN, NAN, NAN, NAN, false};   // from the sensors
Reading input;                                     // what the decisions use (live or demo)

int level = LEVEL_GOOD;
int soonLevel = LEVEL_GOOD;
int ventNeed = 0;                  // 0-100 %, how much the room needs fresh air
char reason[24] = "Air is fresh";

float basePm = NAN, baseTemp = NAN, baseHumid = NAN;   // the room's normal air
bool learning = true;
bool demoActive = false;
unsigned long seconds = 0;          // seconds since start-up
unsigned long lastSecondMs = 0;

void setup() {
  Serial.begin(115200);
  outputsBegin();
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(100000);
  oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  dht.begin();

  showSplash();
  logBanner();
  checkI2c();
  selfTest();
  cloudBegin();
  startLearning();
}

void loop() {
  readPir();
  checkButton();
  cloudUpdate();
  webUpdate();

  if (millis() - lastSecondMs < 1000) return;   // everything below runs once a second
  lastSecondMs = millis();
  seconds++;

  readPm();
  readDht();
  input = live;
  if (demoActive) demoUpdate();

  if (learning) learnUpdate();
  else decide();


  showScreen();
  logRow();
}
