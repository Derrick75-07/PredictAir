// PredictAir - Step 5 (v2): PIR occupancy + DHT11 + SN-GCJA5 PM + DS3231 RTC + OLED
// Board: DOIT ESP32 DEVKIT V1  (I2C: SDA = GPIO21, SCL = GPIO22, DHT11 = GPIO4, PIR = GPIO27)
// Libraries: Adafruit SSD1306, Adafruit GFX, RTClib,
//            "DHT sensor library" by Adafruit (+ "Adafruit Unified Sensor")  - no new library for the PIR
//
// Grove DHT11 wiring (Grove cable colours):
//   Black  GND -> GND
//   Red    VCC -> 3V3
//   White  NC  -> not connected
//   Yellow SIG -> GPIO4
//
// HC-SR501 PIR wiring (pins under the white dome: VCC, OUT, GND):
//   VCC -> VIN (5 V)
//   OUT -> GPIO27   (the PIR outputs 3.3 V, safe for the ESP32)
//   GND -> GND
//   Jumper: set to H (repeat trigger). Time pot: fully anticlockwise (shortest).
//
// v2 fixes:
//   - GPIO27 uses the ESP32's internal pull-down, so a loose OUT wire reads 'no motion'
//     instead of floating HIGH (which looked like permanent motion).
//   - 60 s PIR warm-up (the HC-SR501 needs up to a minute to settle).
//   - Shows how long the PIR output has been HIGH, and warns if it never goes LOW
//     (Time knob turned up, sensor facing you, or wiring problem).
//
// SN-GCJA5 wiring: pin 1 TX not connected, pin 2 SDA -> GPIO21, pin 3 SCL -> GPIO22,
//                  pin 4 GND -> GND, pin 5 VDD -> VIN (5 V)

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <RTClib.h>
#include <DHT.h>
#include <esp_system.h>

// ---------- Pins and addresses ----------
#define SDA_PIN    21
#define SCL_PIN    22
#define DHT_PIN    4
#define DHT_TYPE   DHT11
#define PIR_PIN    27
#define LED_PIN    2          // blue LED on the DOIT board: lights while motion is seen
#define OLED_ADDR  0x3C
#define PM_ADDR    0x33

// ---------- SN-GCJA5 registers ----------
#define REG_PM_BLOCK 0x00   // PM1.0 (0x00), PM2.5 (0x04), PM10 (0x08): 4 bytes each, LSB first, x0.001 ug/m3
#define REG_STATUS   0x26

#define PM_STARTUP_MS   10000UL   // sensor starts sending data ~8 s after power-up
#define PM_STABLE_MS    30000UL   // readings settle after ~28 s
#define PM_MAX_VALID    2000.0    // anything above this is a bad read
#define UPDATE_MS       1000UL    // screen + PM update every second
#define DHT_MS          2000UL    // DHT11 can only be read every ~1-2 s
#define PIR_WARMUP_MS   60000UL   // HC-SR501 gives false triggers for up to ~60 s after power-up
#define PIR_STUCK_MS    300000UL  // HIGH for 5 min without a break = something is wrong
#define OCCUPIED_HOLD_MS 60000UL  // room counts as occupied for 60 s after the last motion

Adafruit_SSD1306 display(128, 64, &Wire, -1);
RTC_DS3231 rtc;
DHT dht(DHT_PIN, DHT_TYPE);

bool  rtcOk = false, rtcStuck = false;
float pm1 = NAN, pm25 = NAN, pm10 = NAN;
uint8_t pmStatus = 0xFF;
bool  pmOk = false;
float tempC = NAN, humidity = NAN;
bool  dhtOk = false;
int   dhtFails = 0;
int   i2cErrors = 0;
uint32_t lastUpdate = 0, lastDht = 0;
uint32_t lastRtcSecond = 0;
int   rtcSameCount = 0;
const char *resetReason = "?";

// Occupancy
bool  motionNow = false;          // PIR output right now
bool  occupied = false;           // motion seen in the last OCCUPIED_HOLD_MS
uint32_t lastMotionMs = 0;
uint32_t motionEvents = 0;        // how many separate motion events since boot
uint32_t highSinceMs = 0;         // when the PIR output last went HIGH
bool  pirStuck = false;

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

bool pmRead(uint8_t reg, uint8_t *buf, uint8_t len) {
  Wire.beginTransmission(PM_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;           // repeated start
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
  if (millis() < PM_STARTUP_MS) { pmOk = false; return; }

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

void readDHT() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  // Reject failed reads and values outside what a DHT11 can measure
  if (isnan(h) || isnan(t) || t < -10 || t > 60 || h < 0 || h > 100) {
    dhtFails++;
    if (dhtFails >= 3) dhtOk = false;   // keep the last good value for 2 misses
    return;
  }
  tempC = t;
  humidity = h;
  dhtOk = true;
  dhtFails = 0;
}

void readPIR() {
  bool m = digitalRead(PIR_PIN) == HIGH;
  digitalWrite(LED_PIN, m ? HIGH : LOW);        // LED mirrors the raw PIR output, even while warming up
  if (millis() < PIR_WARMUP_MS) { motionNow = false; occupied = false; return; }
  if (m && !motionNow) { motionEvents++; highSinceMs = millis(); }   // new motion event
  pirStuck = m && (millis() - highSinceMs) > PIR_STUCK_MS;
  motionNow = m;
  if (m) lastMotionMs = millis();
  occupied = lastMotionMs != 0 && (millis() - lastMotionMs) < OCCUPIED_HOLD_MS;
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

  // Row 2: PM2.5 big number (max 4 characters wide)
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

  // Row 4: temperature and humidity
  display.setCursor(0, 45);
  if (dhtOk) display.printf("Temp %4.1fC  RH %3.0f%%", tempC, humidity);
  else       display.print("Temp  --.-C  RH  --%");

  // Row 5: occupancy (left) + status (right)
  display.setCursor(0, 56);
  if (millis() < PIR_WARMUP_MS) display.printf("PIR wait %2lus", (unsigned long)((PIR_WARMUP_MS - millis()) / 1000));
  else if (pirStuck)            display.print("PIR STUCK HI");
  else if (motionNow)           display.printf("MOTION %4lus", (unsigned long)((millis() - highSinceMs) / 1000));
  else if (occupied)            display.printf("OCCUP. %4lus", (unsigned long)((OCCUPIED_HOLD_MS - (millis() - lastMotionMs)) / 1000));
  else                          display.print("Room: EMPTY");
  display.setCursor(80, 56);
  if (rtcStuck)                        display.print("RTC ERR");
  else if (millis() >= PM_STARTUP_MS && !pmOk) display.print("PM ERR");
  else                                 display.printf("Up%5lus", (unsigned long)(millis() / 1000));

  display.display();
}

// ---------- Setup ----------
void setup() {
  Serial.begin(115200);
  delay(1000);
  resetReason = resetReasonText();
  Serial.println();
  Serial.println("PredictAir Step 5 v2 - PIR + DHT11 + SN-GCJA5 + RTC + OLED");
  Serial.printf("Last reset reason: %s\n", resetReason);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);
  Wire.setTimeOut(50);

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
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    Serial.println("RTC had lost power - time set from compile time");
  }

  dht.begin();

  pinMode(PIR_PIN, INPUT_PULLDOWN);   // loose wire = LOW, never a false 'motion'
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  Serial.println("PIR warming up for 60 s - point it away from you or cover it");
}

// ---------- Loop (non-blocking) ----------
void loop() {
  uint32_t nowMs = millis();

  readPIR();   // check every pass so short movements are not missed

  if (nowMs - lastDht >= DHT_MS) {
    lastDht = nowMs;
    readDHT();
  }

  if (nowMs - lastUpdate < UPDATE_MS) return;
  lastUpdate = nowMs;

  readPMSensor();
  if (i2cErrors >= 5) recoverI2C();

  char timeStr[9] = "--:--:--";
  if (rtcOk) {
    DateTime now = rtc.now();
    uint32_t t = now.unixtime();
    if (t == lastRtcSecond) rtcSameCount++; else rtcSameCount = 0;
    lastRtcSecond = t;
    rtcStuck = rtcSameCount >= 3;
    snprintf(timeStr, sizeof(timeStr), "%02d:%02d:%02d", now.hour(), now.minute(), now.second());
  }

  Serial.printf("%s  ", timeStr);
  if (pmOk) Serial.printf("PM1.0 %.1f  PM2.5 %.1f  PM10 %.1f ug/m3  ", pm1, pm25, pm10);
  else      Serial.printf("PM: %s  ", millis() < PM_STARTUP_MS ? "starting" : "no data");
  if (dhtOk) Serial.printf("Temp %.1f C  RH %.0f %%  ", tempC, humidity);
  else       Serial.print("DHT11: no data  ");
  if (millis() < PIR_WARMUP_MS) Serial.print("PIR: warming up");
  else {
    Serial.printf("PIR pin: %s  room %s  events %lu", motionNow ? "HIGH (motion)" : "LOW", occupied ? "OCCUPIED" : "EMPTY", (unsigned long)motionEvents);
    if (motionNow) Serial.printf("  high for %lus", (unsigned long)((millis() - highSinceMs) / 1000));
    if (pirStuck)  Serial.print("  <-- STUCK: turn the Time knob anticlockwise / point the PIR away");
  }
  Serial.println();

  drawScreen(timeStr);
}
