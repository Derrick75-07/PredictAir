/*
  PredictAir — predictive indoor air quality monitoring and smart ventilation
  Board: DOIT ESP32 DevKit V1

  Settings live in config.h. Wiring: docs/wiring.md.
  Button (BOOT): short press = guided demo, hold 3 s = re-learn the room baseline.
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <RTClib.h>
#include <DHT.h>
#include <esp_system.h>
#include "config.h"

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
RTC_DS3231 rtc;
DHT dht(PIN_DHT, DHT11);

// --- Sensors ---------------------------------------------------------------
Reading live  = {NAN, NAN, NAN, NAN, NAN, false, false};
Reading input = live;                  // what the logic uses: live readings or demo values
bool pmReady = false, pmHealthy = true, dhtReady = false, rtcReady = false;
unsigned long lastMotionMs = 0;
int pmFails = 0, dhtFails = 0;

float pmHistory[HISTORY_LEN];          // newest value at the end
int historyCount = 0;

// --- Room baseline ---------------------------------------------------------
float basePm = NAN, baseTemp = NAN, baseHumidity = NAN;
bool learning = true;
unsigned long learnStartMs = 0;
double sumPm = 0, sumTemp = 0, sumHumidity = 0;
int countPm = 0, countDht = 0;

// --- Decision ----------------------------------------------------------------
Level level = LEVEL_GOOD;
Level pendingLevel = LEVEL_GOOD;
int pendingSeconds = 0;
int ventNeed = 0;                      // 0–100 %
char reason[24] = "Air is normal";

// --- Outputs -----------------------------------------------------------------
int windowAngle = WINDOW_SHUT, windowTarget = WINDOW_SHUT;
bool servoMoving = false;
unsigned long servoStepMs = 0, servoArrivedMs = 0;
int beepToggles = 0;
unsigned long beepToggleMs = 0, lastAlarmMs = 0;
bool buzzerOn = false;
unsigned long buttonDownMs = 0;
bool longPressHandled = false;

// --- Demo --------------------------------------------------------------------
bool demoActive = false;
int demoScene = 0;
unsigned long demoSceneMs = 0;

// --- Cloud -------------------------------------------------------------------
bool cloudLastOk = false;
unsigned long cloudUploads = 0;

unsigned long lastTickMs = 0, lastDhtMs = 0;
int logSeconds = 0;

void setup() {
  outputsBegin();
  Serial.begin(115200);
  delay(300);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(100000);
  Wire.setTimeOut(50);

  screenBegin();
  screenSplash();
  if (esp_reset_reason() == ESP_RST_BROWNOUT) {
    Serial.println("Warning: last restart was a brownout (5 V supply dipped)");
    screenMessage("POWER DIP", "Check 470uF cap + USB");
    delay(3000);
  }

  sensorsBegin();
  selfTest();
  cloudBegin();
  startLearning();

  Serial.println("time,level,vent_pct,pm25,pm25_forecast,pm10,temp_c,humidity_pct,occupied,window_deg,reason");
}

void loop() {
  readPir();
  buttonUpdate();
  outputsUpdate();
  cloudUpdate();

  unsigned long now = millis();
  if (now - lastDhtMs >= 2000) {
    lastDhtMs = now;
    readDht();
  }
  if (now - lastTickMs < 1000) return;   // everything below runs once per second
  lastTickMs = now;

  readPm();

  if (demoActive) demoUpdate();   // may end the demo
  if (!demoActive) {
    live.pmForecast = forecastPm();
    input = live;
  }
  if (demoActive || pmReady) addToHistory(input.pm25);

  if (learning && !demoActive) {
    learnUpdate();
  } else {
    decide();
  }

  screenUpdate();
  logLine();
}

void logLine() {
  if (demoActive || learning || ++logSeconds < 5) return;   // one line every 5 seconds
  logSeconds = 0;
  Serial.printf("%s,%s,%d,%.1f,%.1f,%.1f,%.1f,%.0f,%d,%d,%s\n",
                timeText(), levelName(level), ventNeed, input.pm25, input.pmForecast, input.pm10,
                input.temperature, input.humidity, input.occupied, windowAngle, reason);
}
