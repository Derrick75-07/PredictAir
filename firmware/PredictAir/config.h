#pragma once

// ---------------------------------------------------------------------------
// Options
// ---------------------------------------------------------------------------
#define USE_THINGSPEAK 0            // 1 = upload to ThingSpeak (needs secrets.h)
#define LOG_CSV        0            // 1 = Serial Monitor prints CSV for spreadsheets
#define BUZZER_PASSIVE 0            // 0 = active buzzer (beeps on its own), 1 = passive (needs a tone)
const unsigned long CLOUD_INTERVAL_MS = 20000;   // free plan: max 1 update / 15 s

// ---------------------------------------------------------------------------
// Pins (DOIT ESP32 DevKit V1)
// ---------------------------------------------------------------------------
const int PIN_SDA       = 21;
const int PIN_SCL       = 22;
const int PIN_DHT       = 4;
const int PIN_PIR       = 27;
const int PIN_SERVO     = 13;
const int PIN_BUZZER    = 25;
const int PIN_LED_GREEN = 16;
const int PIN_LED_AMBER = 17;
const int PIN_LED_RED   = 18;
const int PIN_LED_BOARD = 2;
const int PIN_BUTTON    = 0;        // BOOT button

const uint8_t OLED_ADDR = 0x3C;
const uint8_t PM_ADDR   = 0x33;     // Panasonic SN-GCJA5

// ---------------------------------------------------------------------------
// Air-quality rules: how far a reading may RISE above the learned room baseline
// before the system reaches ALERT. WARNING starts at one third of that rise.
// ---------------------------------------------------------------------------
const float PM_ALERT_RISE   = 15.0;   // µg/m³ PM2.5 (current or 5-min forecast)
const float RH_ALERT_RISE   = 15.0;   // % relative humidity (room humidity drifts a few % by itself)
const float TEMP_ALERT_RISE = 4.0;    // °C (DHT11 is only accurate to about ±2 °C)

const int WARN_AT    = 33;            // ventilation need (%) to enter WARNING
const int ALERT_AT   = 100;           // ... to enter ALERT
const int WARN_EXIT  = 25;            // hysteresis: must drop below these to step down
const int ALERT_EXIT = 85;

// ---------------------------------------------------------------------------
// Window (servo angle in degrees)
// ---------------------------------------------------------------------------
const int WINDOW_SHUT = 0;
const int WINDOW_HALF = 45;
const int WINDOW_OPEN = 90;

// ---------------------------------------------------------------------------
// Timing
// ---------------------------------------------------------------------------
const unsigned long LEARN_MS         = 30000;  // learn the room baseline at start-up
const unsigned long PM_STARTUP_MS    = 10000;  // SN-GCJA5 needs ~8 s before data is valid
const unsigned long PM_SETTLE_MS     = 20000;  // ignore PM for 20 s after the fan (re)starts
const unsigned long PIR_WARMUP_MS    = 60000;
const unsigned long OCCUPIED_HOLD_MS = 60000;  // room stays "occupied" 60 s after motion
const unsigned long ALARM_REPEAT_MS  = 30000;
const unsigned long DEMO_ALARM_REPEAT_MS = 10000;
const unsigned long LONG_PRESS_MS    = 3000;
const int CONFIRM_SECONDS = 3;                 // a new level must hold this long
const int HISTORY_LEN     = 60;                // seconds of PM2.5 kept for graph + forecast
const float FORECAST_MIN_SLOPE = 0.03;         // µg/m³ per second; smaller trends are noise
const float SMOOTHING = 0.3;                   // 0..1, higher = follows changes faster
const float BASELINE_FOLLOW_S = 300;           // while GOOD, the baseline follows slow changes (~5 min)

// ---------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------
enum Level { LEVEL_GOOD, LEVEL_WARNING, LEVEL_ALERT };

struct Reading {
  float pm25;
  float pm10;
  float pmForecast;   // PM2.5 expected in 5 minutes
  float temperature;
  float humidity;
  bool  occupied;
  bool  motion;
};
