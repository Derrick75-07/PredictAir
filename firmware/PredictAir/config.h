// PredictAir settings: options, pins, limits and timings

#define USE_THINGSPEAK 1   // 1 = Wi-Fi on: ThingSpeak upload + live website (needs secrets.h, 2.4 GHz)
#define BUZZER_PASSIVE 0   // 0 = active buzzer, 1 = passive buzzer (needs a tone)

// Pins (DOIT ESP32 DevKit V1)
const int PIN_SDA       = 21;
const int PIN_SCL       = 22;
const int PIN_DHT       = 4;
const int PIN_PIR       = 27;
const int PIN_SERVO     = 13;
const int PIN_BUZZER    = 25;
const int PIN_LED_GREEN = 16;
const int PIN_LED_AMBER = 17;
const int PIN_LED_RED   = 18;
const int PIN_BUTTON    = 0;    // BOOT button

const int PM_ADDR   = 0x33;     // Panasonic SN-GCJA5
const int OLED_ADDR = 0x3C;

// Air levels
const int LEVEL_GOOD    = 0;
const int LEVEL_WARNING = 1;
const int LEVEL_ALERT   = 2;
const char *LEVEL_NAME[3]  = {"GOOD", "WARNING", "ALERT"};
const char *WINDOW_NAME[3] = {"shut", "half", "open"};

// ALERT when a reading is this much above the room's normal air. WARNING starts at half of it.
const float PM_ALERT_RISE    = 15;   // ug/m3  (WARNING at +7.5)
const float HUMID_ALERT_RISE = 20;   // %      (WARNING at +10, normal swings are about 5)
const float TEMP_ALERT_RISE  = 4;    // C      (WARNING at +2, the DHT11 is only accurate to about 2 C)

const int WINDOW_ANGLE[3] = {0, 45, 90};   // shut, half open, open

// Timings (seconds)
const unsigned long LEARN_S        = 30;   // learn the room's normal air
const unsigned long PIR_WARMUP_S   = 60;   // the PIR gives false triggers at first
const unsigned long OCCUPIED_S     = 60;   // room counts as occupied for 1 min after motion
const unsigned long ALARM_REPEAT_S = 60;   // repeat the alarm once a minute while the air is still bad
const unsigned long UPLOAD_S       = 20;   // ThingSpeak allows one update every 15 s

const unsigned long TS_CHANNEL = 3620069;  // ThingSpeak channel ID

// The ESP32's own Wi-Fi for the live website: join it, then open http://192.168.4.1
#define WEB_WIFI_NAME     "PredictAir"
#define WEB_WIFI_PASSWORD "predictair"     // at least 8 characters
