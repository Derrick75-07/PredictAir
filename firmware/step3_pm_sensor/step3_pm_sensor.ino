// PredictAir - Step 3 (v2): Panasonic SN-GCJA5 PM sensor + DS3231 RTC + OLED
// Board: DOIT ESP32 DEVKIT V1  (I2C: SDA = GPIO21, SCL = GPIO22)
// Libraries: Adafruit SSD1306, Adafruit GFX, RTClib (already installed)
//
// SN-GCJA5 wiring (5-pin connector, count from the TX end):
//   Pin 1 TX  -> not connected
//   Pin 2 SDA -> GPIO21
//   Pin 3 SCL -> GPIO22
//   Pin 4 GND -> GND
//   Pin 5 VDD -> VIN (5 V)   <-- must be 5 V, never 3V3
//
// What v2 fixes:
//   - Reads the PM sensor the way it expects (repeated start, one 12-byte block).
//   - Throws away invalid readings (e.g. 4294967 from an empty bus) instead of showing them.
//   - Waits for the sensor's start-up time before trusting the data.
//   - Fixed screen layout: numbers can no longer run into other text.
//   - Non-blocking loop with an uptime counter, so you can see it is alive.
//   - Shows WHY the board last restarted (power, brownout, crash...) on screen and Serial.
//   - Detects a frozen clock and recovers the I2C bus after repeated errors.

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <RTClib.h>
#include <esp_system.h>

// ---------- Pins and addresses ----------
#define SDA_PIN    21
#define SCL_PIN    22
#define OLED_ADDR  0x3C
#define PM_ADDR    0x33

// ---------- SN-GCJA5 registers ----------
#define REG_PM_BLOCK 0x00   // PM1.0 (0x00), PM2.5 (0x04), PM10 (0x08): 4 bytes each, LSB first, x0.001 ug/m3
#define REG_STATUS   0x26

#define PM_STARTUP_MS   10000UL   // sensor starts sending data ~8 s after power-up
#define PM_STABLE_MS    30000UL   // readings settle after ~28 s
#define PM_MAX_VALID    2000.0    // anything above this is a bad read, not real air
#define UPDATE_MS       1000UL    // sensor updates once per second

Adafruit_SSD1306 display(128, 64, &Wire, -1);
RTC_DS3231 rtc;

bool  rtcOk = false;
bool  rtcStuck = false;
float pm1 = NAN, pm25 = NAN, pm10 = NAN;
uint8_t pmStatus = 0xFF;
bool  pmOk = false;
int   i2cErrors = 0;
uint32_t lastUpdate = 0;
uint32_t lastRtcSecond = 0;
int   rtcSameCount = 0;
const char *resetReason = "?";

// ---------- Helpers ----------
const char *resetReasonText() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:  return "power-on";
    case ESP_RST_EXT:      return "EN button";
    case ESP_RST_SW:       return "software";
    case ESP_RST_PANIC:    return "CRASH";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:      return "WATCHDOG";
    case ESP_RST_BROWNOUT: return "BROWNOUT";
    default:               return "other";
  }
}

// Read 'len' bytes from the PM sensor starting at 'reg' (repeated start, like the datasheet).
bool pmRead(uint8_t reg, uint8_t *buf, uint8_t len) {
  Wire.beginTransmission(PM_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;           // no STOP: repeated start
  if (Wire.requestFrom((uint8_t)PM_ADDR, len) != len) return false;
  for (uint8_t i = 0; i < len; i++) buf[i] = Wire.read();
  return true;
}

uint32_t le32(const uint8_t *b) {
  return (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
}

void recoverI2C() {
  Serial.println("I2C: too many errors - restarting the bus");
  Wire.end();
  delay(10);
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);
  Wire.setTimeOut(50);
  i2cErrors = 0;
}

void readPMSensor() {
  if (millis() < PM_STARTUP_MS) { pmOk = false; return; }   // no data yet, don't read garbage

  uint8_t b[12];
  if (!pmRead(REG_PM_BLOCK, b, 12)) { pmOk = false; i2cErrors++; return; }

  uint32_t r1 = le32(b), r25 = le32(b + 4), r10 = le32(b + 8);
  if (r1 == 0xFFFFFFFF || r25 == 0xFFFFFFFF || r10 == 0xFFFFFFFF) { pmOk = false; i2cErrors++; return; }

  float v1 = r1 / 1000.0, v25 = r25 / 1000.0, v10 = r10 / 1000.0;
  if (v1 > PM_MAX_VALID || v25 > PM_MAX_VALID || v10 > PM_MAX_VALID) { pmOk = false; i2cErrors++; return; }

  pm1 = v1; pm25 = v25; pm10 = v10;
  pmOk = true;
  i2cErrors = 0;

  uint8_t s;
  if (pmRead(REG_STATUS, &s, 1)) pmStatus = s;
}

void drawScreen(const char *timeStr) {
  display.clearDisplay();
  display.setTextSize(1);

  // Row 1: title + time
  display.setCursor(0, 0);
  display.print("PredictAir");
  display.setCursor(80, 0);
  display.print(timeStr);
  display.drawFastHLine(0, 10, 128, SSD1306_WHITE);

  // Row 2: PM2.5 big number (max 4 characters wide, so it never overlaps)
  display.setCursor(0, 18);
  display.print("PM2.5");
  display.setTextSize(2);
  display.setCursor(36, 14);
  if (pmOk) {
    if (pm25 > 999) display.print(">999");
    else            display.printf("%4.0f", pm25);
  } else {
    display.print("  --");
  }
  display.setTextSize(1);
  display.setCursor(90, 18);
  display.print("ug/m3");

  // Row 3: PM1.0 and PM10
  display.setCursor(0, 34);
  if (pmOk) display.printf("PM1 %4.0f   PM10 %4.0f", pm1, pm10);
  else      display.print("PM1   --   PM10   --");

  // Row 4: sensor state
  display.setCursor(0, 45);
  if (millis() < PM_STARTUP_MS)      display.print("Sensor: starting...");
  else if (!pmOk)                     display.print("Sensor: NO DATA");
  else if (millis() < PM_STABLE_MS)   display.print("Sensor: warming up");
  else                                display.printf("Sensor: OK  st:%02X", pmStatus);

  // Row 5: uptime + last reset reason (uptime going up = loop is alive)
  display.setCursor(0, 56);
  display.printf("Up %lus  %s", (unsigned long)(millis() / 1000), rtcStuck ? "RTC STUCK" : resetReason);

  display.display();
}

// ---------- Setup ----------
void setup() {
  Serial.begin(115200);
  delay(1000);
  resetReason = resetReasonText();
  Serial.println();
  Serial.println("PredictAir Step 3 v2 - SN-GCJA5 + RTC + OLED");
  Serial.printf("Last reset reason: %s\n", resetReason);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);
  Wire.setTimeOut(50);   // never hang forever on a bad bus

  Serial.println("I2C scan (expect 0x33 PM, 0x3C OLED, 0x57 + 0x68 RTC):");
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) Serial.printf("  found 0x%02X\n", addr);
  }

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED not found - stopping");
    while (true) delay(1000);
  }
  display.setTextColor(SSD1306_WHITE, SSD1306_BLACK);
  display.clearDisplay();
  display.display();

  rtcOk = rtc.begin();
  if (!rtcOk) {
    Serial.println("RTC not found");
  } else if (rtc.lostPower()) {
    // Only happens after the RTC itself lost power (no coin battery fitted).
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    Serial.println("RTC had lost power - time set from compile time");
  }
}

// ---------- Loop (non-blocking) ----------
void loop() {
  if (millis() - lastUpdate < UPDATE_MS) return;
  lastUpdate = millis();

  readPMSensor();
  if (i2cErrors >= 5) recoverI2C();

  char timeStr[9] = "--:--:--";
  if (rtcOk) {
    DateTime now = rtc.now();
    uint32_t t = now.unixtime();
    // Clock sanity check: if the seconds never change, the RTC is not running
    if (t == lastRtcSecond) rtcSameCount++; else rtcSameCount = 0;
    lastRtcSecond = t;
    rtcStuck = rtcSameCount >= 3;
    snprintf(timeStr, sizeof(timeStr), "%02d:%02d:%02d", now.hour(), now.minute(), now.second());
  }

  if (pmOk) {
    Serial.printf("%s  PM1.0 %.1f  PM2.5 %.1f  PM10 %.1f ug/m3  status 0x%02X  up %lus\n",
                  timeStr, pm1, pm25, pm10, pmStatus, (unsigned long)(millis() / 1000));
  } else {
    Serial.printf("%s  PM: %s  up %lus\n", timeStr,
                  millis() < PM_STARTUP_MS ? "starting" : "no valid data", (unsigned long)(millis() / 1000));
  }
  if (rtcStuck) Serial.println("WARNING: RTC time is not moving");

  drawScreen(timeStr);
}
