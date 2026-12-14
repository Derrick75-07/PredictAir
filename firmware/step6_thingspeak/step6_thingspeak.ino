// PredictAir - Step 6: ThingSpeak upload over Wi-Fi + internet time (all Step 1-5 sensors)
// Board: DOIT ESP32 DevKit V1 · Libraries: Adafruit SSD1306, RTClib, DHT sensor library
// Copy secrets_example.h to secrets.h and fill it in. The ESP32 needs a 2.4 GHz network.
// Samples wait in a queue while Wi-Fi is down and are sent later (ThingSpeak: 1 update / 15 s).

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <RTClib.h>
#include <DHT.h>
#include <esp_system.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <time.h>
#include "secrets.h"   // WIFI_SSID, WIFI_PASSWORD, TS_WRITE_KEY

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
#define SAMPLE_MS       20000UL   // take a ThingSpeak sample every 20 s
#define SEND_MS         16000UL   // try to send one queued sample every 16 s (limit is 15 s)
#define WIFI_RETRY_MS   30000UL   // how often to retry a lost Wi-Fi connection
#define QUEUE_SIZE      60        // 60 samples x 20 s = 20 minutes of offline buffering
#define TZ_DUBLIN       "GMT0IST,M3.5.0/1,M10.5.0"   // Irish time incl. summer time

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

// ---------- ThingSpeak queue ----------
struct Sample {
  time_t utc;          // 0 = time unknown (ThingSpeak will use the arrival time)
  float pm25, pm10, temp, rh;
  int occupied;
};
Sample queueBuf[QUEUE_SIZE];
int qHead = 0, qCount = 0;          // oldest sample at qHead
uint32_t lastSample = 0, lastSend = 0, lastWifiTry = 0;
uint32_t sentOk = 0, sentFail = 0, dropped = 0;
bool timeSynced = false;
bool lastSendOk = false;

// Wi-Fi diagnostics (v2)
volatile int lastDisconnectReason = 0;   // ESP32 reason code from the last failed attempt
const char *wifiProblem = "connecting";  // short text shown on the OLED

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

// ---------- Wi-Fi + time ----------
// Turn the ESP32's disconnect reason code into plain English
const char *reasonText(int r) {
  switch (r) {
    case 201: return "NETWORK NOT FOUND";     // name wrong, 5 GHz only, or out of range
    case 15:  case 202: case 204: case 2:
              return "WRONG PASSWORD";        // 4-way handshake / auth failed
    case 203: return "ASSOC FAILED";
    case 200: return "BEACON TIMEOUT";        // signal too weak
    case 8:   return "LEFT NETWORK";
    default:  return "FAILED";
  }
}

const char *shortReason(int r) {
  switch (r) {
    case 201: return "NOT FOUND";
    case 15: case 202: case 204: case 2: return "BAD PASS";
    case 200: return "WEAK SIG";
    default:  return "FAIL";
  }
}

void onWiFiEvent(WiFiEvent_t event, WiFiEventInfo_t info) {
  if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
    lastDisconnectReason = info.wifi_sta_disconnected.reason;
  } else if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
    lastDisconnectReason = 0;
  }
}

// List nearby networks and say whether ours is visible (runs when a connection fails)
void diagnoseWiFi() {
  Serial.println("Wi-Fi diagnosis: scanning for 2.4 GHz networks...");
  int n = WiFi.scanNetworks();
  bool found = false;
  for (int i = 0; i < n; i++) {
    bool match = WiFi.SSID(i) == String(WIFI_SSID);
    if (match) found = true;
    Serial.printf("  %s%-32s  signal %4d dBm  channel %2d%s\n",
                  match ? ">> " : "   ", WiFi.SSID(i).c_str(), WiFi.RSSI(i), WiFi.channel(i),
                  WiFi.encryptionType(i) == WIFI_AUTH_WPA2_ENTERPRISE ? "  (ENTERPRISE - not supported)" : "");
  }
  WiFi.scanDelete();
  if (!found) {
    Serial.printf("  Your network \"%s\" is NOT in the list.\n", WIFI_SSID);
    Serial.println("  -> Check the name in secrets.h (exact spelling, capitals, spaces).");
    Serial.println("  -> The ESP32 only sees 2.4 GHz. Use a 2.4 GHz network or a phone hotspot");
    Serial.println("     (iPhone: Personal Hotspot > Maximise Compatibility ON).");
    wifiProblem = "NOT FOUND";
  } else {
    Serial.println("  Your network IS visible, so the name is right.");
    Serial.println("  -> If the reason says WRONG PASSWORD, re-type the password in secrets.h.");
    Serial.println("  -> College / eduroam networks need a username and do NOT work with the ESP32.");
  }
}

void startWiFi() {
  WiFi.onEvent(onWiFiEvent);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lastWifiTry = millis();
  Serial.printf("Wi-Fi: connecting to \"%s\"...\n", WIFI_SSID);
}

void checkWiFi() {
  static bool wasConnected = false;
  static bool diagnosed = false;
  if (WiFi.status() == WL_CONNECTED) {
    if (!wasConnected) {
      Serial.printf("Wi-Fi: CONNECTED  IP %s  signal %d dBm\n",
                    WiFi.localIP().toString().c_str(), WiFi.RSSI());
      wasConnected = true;
      diagnosed = false;
    }
    wifiProblem = "";
    return;
  }
  wasConnected = false;
  if (lastDisconnectReason) wifiProblem = shortReason(lastDisconnectReason);

  if (millis() - lastWifiTry >= WIFI_RETRY_MS) {
    Serial.printf("Wi-Fi: not connected - reason %d (%s)\n",
                  lastDisconnectReason, lastDisconnectReason ? reasonText(lastDisconnectReason) : "still trying");
    WiFi.disconnect();
    if (!diagnosed) { diagnoseWiFi(); diagnosed = true; }   // scan once per outage
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    lastWifiTry = millis();
  }
}

// After Wi-Fi connects, get the real time from the internet and copy it into the RTC
void checkTimeSync() {
  if (timeSynced || WiFi.status() != WL_CONNECTED) return;
  static bool started = false;
  if (!started) {
    configTzTime(TZ_DUBLIN, "pool.ntp.org", "time.google.com");
    started = true;
  }
  struct tm local;
  if (getLocalTime(&local, 10)) {
    timeSynced = true;
    if (rtcOk) {
      rtc.adjust(DateTime(local.tm_year + 1900, local.tm_mon + 1, local.tm_mday,
                          local.tm_hour, local.tm_min, local.tm_sec));
    }
    Serial.printf("Time synced from the internet: %02d:%02d:%02d (RTC updated)\n",
                  local.tm_hour, local.tm_min, local.tm_sec);
  }
}

// ---------- ThingSpeak ----------
void queueSample() {
  Sample s;
  s.utc = timeSynced ? time(nullptr) : 0;
  s.pm25 = pmOk ? pm25 : NAN;
  s.pm10 = pmOk ? pm10 : NAN;
  s.temp = dhtOk ? tempC : NAN;
  s.rh   = dhtOk ? humidity : NAN;
  s.occupied = (millis() < PIR_WARMUP_MS) ? -1 : (occupied ? 1 : 0);

  if (qCount == QUEUE_SIZE) {               // full: drop the oldest
    qHead = (qHead + 1) % QUEUE_SIZE;
    qCount--;
    dropped++;
  }
  queueBuf[(qHead + qCount) % QUEUE_SIZE] = s;
  qCount++;
}

void addField(String &url, int n, float v, int decimals) {
  if (isnan(v)) return;                      // missing reading: leave the field empty
  url += "&field" + String(n) + "=" + String(v, decimals);
}

// Send the oldest queued sample. Returns true if ThingSpeak accepted it.
bool sendOldest() {
  if (qCount == 0 || WiFi.status() != WL_CONNECTED) return false;
  Sample &s = queueBuf[qHead];

  String url = "http://api.thingspeak.com/update?api_key=";
  url += TS_WRITE_KEY;
  addField(url, 1, s.pm25, 1);
  addField(url, 2, s.pm10, 1);
  addField(url, 3, s.temp, 1);
  addField(url, 4, s.rh, 0);
  if (s.occupied >= 0) url += "&field5=" + String(s.occupied);

  // Samples that waited in the queue keep their real timestamp
  if (s.utc != 0 && time(nullptr) - s.utc > 30) {
    char iso[25];
    struct tm t;
    gmtime_r(&s.utc, &t);
    strftime(iso, sizeof(iso), "%Y-%m-%dT%H:%M:%SZ", &t);
    url += "&created_at=";
    url += iso;
  }

  HTTPClient http;
  http.setTimeout(5000);
  http.begin(url);
  int code = http.GET();
  String body = code > 0 ? http.getString() : "";
  http.end();

  // ThingSpeak replies with the new entry number, or "0" if it rejected the update
  long entry = body.toInt();
  if (code == 200 && entry > 0) {
    qHead = (qHead + 1) % QUEUE_SIZE;
    qCount--;
    sentOk++;
    Serial.printf("ThingSpeak: entry %ld saved (%d still queued)\n", entry, qCount);
    return true;
  }
  sentFail++;
  Serial.printf("ThingSpeak: failed (HTTP %d, reply \"%s\") - will retry\n", code, body.c_str());
  return false;
}

void drawScreen(const char *timeStr) {
  display.clearDisplay();
  display.setTextSize(1);

  // Row 1: Wi-Fi / cloud status + time
  display.setCursor(0, 0);
  if (WiFi.status() != WL_CONNECTED) display.printf("%-10s", wifiProblem[0] ? wifiProblem : "NO WIFI");
  else if (qCount > 1)               display.printf("WiFi  q%d", qCount);
  else                               display.printf("WiFi tx%lu", (unsigned long)sentOk);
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
  Serial.println("PredictAir Step 6 v2 - ThingSpeak + PIR + DHT11 + SN-GCJA5 + RTC + OLED");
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

  startWiFi();
}

// ---------- Loop (non-blocking) ----------
void loop() {
  uint32_t nowMs = millis();

  readPIR();   // check every pass so short movements are not missed
  checkWiFi();
  checkTimeSync();

  if (nowMs - lastSample >= SAMPLE_MS && nowMs > PM_STABLE_MS) {
    lastSample = nowMs;
    queueSample();
  }
  if (nowMs - lastSend >= SEND_MS && qCount > 0 && WiFi.status() == WL_CONNECTED) {
    lastSend = nowMs;
    lastSendOk = sendOldest();
  }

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
