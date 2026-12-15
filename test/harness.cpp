// Simulation harness: appended after the merged sketch.
#include "font5x8.h"
#include "esp_system.h"
#include <functional>
#include <map>

uint32_t simNow = 0;
int pinOut[40], pinIn[40], pinMode_[40];
LedcChannel ledcCh[16];
uint32_t ledcTimerFreq[4], ledcTimerRes[4], ledcDuty[40];
bool i2cPresent[128];
float simPm25 = 10, simPm10 = 13;
bool simPmGarbage = false;
uint8_t simPmStatus = 0;
int simI2cWrites = 0, simI2cBegins = 0;
int simResetReason = ESP_RST_POWERON;
bool simDhtPresent = true, simRtcPresent = true;
float simTemp = 21.0, simRh = 52;
SerialClass Serial;
TwoWire Wire;
#if USE_THINGSPEAK
WiFiClass WiFi;
ThingSpeakClass ThingSpeak;
#endif
bool simWifiUp = false;
uint32_t simWifiSince = 0;
int simUploads = 0, simUploadCode = 200;
bool simWifiPlan = true;

int beepStarts = 0;
std::vector<uint32_t> beepTimes;
bool captureFrames = false;
std::vector<std::pair<uint32_t, std::vector<uint8_t>>> frames;
std::vector<std::string> warnings;
FILE *serialLog = nullptr;

void simDigitalWrite(int p, int v) {
  if (p == PIN_BUZZER && v && !pinOut[p]) { beepStarts++; beepTimes.push_back(simNow); }
  pinOut[p] = v;
}
void simDelay(uint32_t ms) { simNow += ms; }

bool ledcAttachChannel(uint8_t pin, uint32_t freq, uint8_t res, uint8_t ch) {
  ledcCh[ch].pin = pin; ledcCh[ch].res = res;
  int timer = (ch / 2) % 4;
  ledcTimerFreq[timer] = freq; ledcTimerRes[timer] = res;
  return true;
}
bool ledcAttach(uint8_t pin, uint32_t freq, uint8_t res) {
  for (int ch = 0; ch < 16; ch++) if (ledcCh[ch].pin < 0) return ledcAttachChannel(pin, freq, res, ch);
  return false;
}
int ledcChannelOf(int pin) { for (int ch = 0; ch < 16; ch++) if (ledcCh[ch].pin == pin) return ch; return -1; }
uint32_t ledcPinFreq(int pin) { int ch = ledcChannelOf(pin); return ch < 0 ? 0 : ledcTimerFreq[(ch / 2) % 4]; }
void ledcWrite(uint8_t pin, uint32_t duty) {
  if (pin == PIN_BUZZER && duty > 0 && ledcDuty[pin] == 0) { beepStarts++; beepTimes.push_back(simNow); }
  ledcDuty[pin] = duty;
}

void SerialClass::writeChar(char c) {
  if (c == '\n') { if (serialLog) fprintf(serialLog, "[%7.2f] %s\n", simNow / 1000.0, line.c_str()); line.clear(); }
  else line += c;
}

void Adafruit_SSD1306::writeChar(char ch) {
  if (ch == '\n') { cy += 8 * size; cx = 0; return; }
  unsigned char c = (unsigned char)ch;
  curText += (c == 248 ? '\xB0' : ch);
  if (cx + 5 * size > 128 || cy + 7 * size > 64 || cx < 0 || cy < 0) {
    char b[160]; snprintf(b, sizeof b, "t=%.1f text out of screen at (%d,%d) size %d", simNow / 1000.0, cx, cy, size);
    warnings.push_back(std::string(b) + " text so far: \"" + curText + "\"");
  }
  for (int i = 0; i < 5; i++) for (int j = 0; j < 8; j++) {
    bool on = FONT[c][i] >> j & 1;
    if (!on && bg < 0) continue;
    fillRect(cx + i * size, cy + j * size, size, size, on ? color : bg);
  }
  if (bg >= 0) fillRect(cx + 5 * size, cy, size, 8 * size, bg);
  cx += 6 * size;
}
void Adafruit_SSD1306::flushWarn() { curText.clear(); }

void simFrame(const uint8_t *fb) {
  if (captureFrames) frames.push_back({simNow, std::vector<uint8_t>(fb, fb + 128 * 64)});
}

int servoAngleFromDuty() {
  uint32_t d = ledcDuty[PIN_SERVO];
  if (!d) return -1;
  return (int)lround(((double)d * 20000 / 16384 - 500) * 180 / 2000);
}

// ---------------------------------------------------------------------------
struct Row { int t; std::string s; };

int main(int argc, char **argv) {
  std::string sc = argc > 1 ? argv[1] : "boot";
  uint32_t start = sc == "wrap" ? 4294867296u : 0;
  simNow = start;
  for (int i = 0; i < 40; i++) pinIn[i] = LOW;
  pinIn[PIN_BUTTON] = HIGH;
  i2cPresent[0x33] = i2cPresent[0x3C] = i2cPresent[0x68] = true;
  serialLog = fopen(("out/" + sc + ".serial.txt").c_str(), "w");
  captureFrames = true;

  uint32_t endT = 140000;
  std::function<void(uint32_t)> script = [](uint32_t) {};
  auto press = [](uint32_t t, uint32_t at, uint32_t len) { if (t >= at && t < at + len) pinIn[PIN_BUTTON] = LOW; else if (t == at + len) pinIn[PIN_BUTTON] = HIGH; };
  auto pirPulse = [](uint32_t t, uint32_t from, uint32_t to, uint32_t every) {
    if (t >= from && t < to) pinIn[PIN_PIR] = ((t - from) % every) < 3000 ? HIGH : LOW; else if (t == to) pinIn[PIN_PIR] = LOW;
  };

  if (sc == "boot") endT = 100000;
  if (sc == "brownout") { simResetReason = ESP_RST_BROWNOUT; endT = 60000; }
  if (sc == "demo") { endT = 140000; script = [&](uint32_t t) { press(t, 50000, 200); }; }
  if (sc == "demo_learning") { endT = 160000; simPm25 = 18; simPm10 = 22; script = [&](uint32_t t) { press(t, 8000, 200); }; }
  if (sc == "demo_stop") { endT = 110000; script = [&](uint32_t t) { press(t, 50000, 200); press(t, 78000, 200); }; }
  if (sc == "rising_pm") {
    endT = 400000;
    script = [&](uint32_t t) {
      double s = t / 1000.0;
      simPm25 = s < 60 ? 10 : s < 200 ? 10 + (s - 60) * 0.12 : s < 260 ? 26.8 : std::max(10.0, 26.8 - (s - 260) * 0.3);
      simPm10 = simPm25 * 1.3;
      pirPulse(t, 0, 400000, 20000);
    };
  }
  if (sc == "kettle") {
    endT = 260000;
    script = [&](uint32_t t) {
      double s = t / 1000.0;
      simRh = s < 70 ? 52 : s < 180 ? 52 + std::min(16.0, (s - 70) * 2) : std::max(52.0, 68 - (s - 180) * 0.5);
      pirPulse(t, 0, 260000, 15000);
    };
  }
  if (sc == "empty_alert") {
    endT = 200000;
    script = [&](uint32_t t) { double s = t / 1000.0; simRh = s < 70 ? 52 : s < 170 ? 68 : 52; pirPulse(t, 130000, 140000, 15000); };
  }
  if (sc == "pm_unplug") { endT = 160000; script = [&](uint32_t t) { i2cPresent[0x33] = !(t >= 60000 && t < 100000); }; }
  if (sc == "pm_garbage") { endT = 120000; script = [&](uint32_t t) { simPmGarbage = t >= 60000 && t < 80000; }; }
  if (sc == "no_pm") { endT = 100000; i2cPresent[0x33] = false; }
  if (sc == "no_dht") { endT = 100000; simDhtPresent = false; script = [&](uint32_t t) { press(t, 50000, 200); }; }
  if (sc == "long_press") {
    endT = 140000;
    script = [&](uint32_t t) { double s = t / 1000.0; simRh = s > 40 && s < 70 ? 68 : 52; pirPulse(t, 0, 140000, 15000); press(t, 60000, 3500); };
  }
  if (sc == "bounce") {
    endT = 80000;
    script = [&](uint32_t t) {
      if (t >= 50000 && t < 50010) pinIn[PIN_BUTTON] = (t % 2) ? LOW : HIGH;
      else if (t >= 50010 && t < 50300) pinIn[PIN_BUTTON] = LOW;
      else if (t >= 50300 && t < 50310) pinIn[PIN_BUTTON] = (t % 2) ? LOW : HIGH;
      else pinIn[PIN_BUTTON] = HIGH;
    };
  }
  if (sc == "slow_drift") {
    endT = 1500000;
    script = [&](uint32_t t) { double s = t / 1000.0; simTemp = 21 + std::min(3.0, s / 300); simRh = 52 + std::min(6.0, s / 200); };
  }
  if (sc == "pm_fault") { endT = 60000; simPmStatus = 0x03; }
  if (sc == "pm_fan_recovers") { endT = 90000; script = [&](uint32_t t) { simPmStatus = t < 40000 ? 0xC3 : ((t / 15000) % 2 ? 0x01 : 0x00); }; }
  if (sc == "pm_fan_flicker") { endT = 120000; script = [&](uint32_t t) { simPmStatus = (t / 10000) % 2 ? 0x03 : 0x00; }; }
  if (sc == "pm_fan_flaky") {
    endT = 260000;
    script = [&](uint32_t t) {
      double s = t / 1000.0;
      bool fault = s < 40 || (s >= 120 && s < 150);
      simPmStatus = fault ? 0xC3 : 0x00;
      double since = s < 120 ? s - 40 : s - 150;
      simPm25 = fault ? 0 : std::min(15.0, since * 1.5);
      simPm10 = simPm25 * 1.3;
      pirPulse(t, 0, 260000, 15000);
    };
  }
  if (sc == "no_wifi") { endT = 90000; simWifiPlan = false; }
  if (sc == "upload_fail") { endT = 90000; simUploadCode = -301; }
  if (sc == "no_oled") { endT = 60000; i2cPresent[0x3C] = false; }
  if (sc == "wrap") { endT = 200000; script = [&](uint32_t t) { press(t, 60000, 200); pirPulse(t, 110000, 200000, 15000); }; }

  script(0);
  setup();
  printf("after setup t=%.2fs  buzzer timer freq=%u Hz  servo timer freq=%u Hz  beeps=%d\n",
         (simNow - start) / 1000.0, ledcPinFreq(PIN_BUZZER), ledcPinFreq(PIN_SERVO), beepStarts);

  FILE *tbl = fopen(("out/" + sc + ".table.txt").c_str(), "w");
  fprintf(tbl, "   t learn demo scn level   need win tgt servo  G A R beeps pm25  fcast  rh    occ reason\n");
  uint32_t lastSec = (uint32_t)(simNow - start) / 1000;
  uint32_t prevE = simNow - start;
  while ((uint32_t)(simNow - start) < endT) {
    uint32_t e = simNow - start;
    for (uint32_t t = prevE; t <= e; t++) {
      script(t);
      if (simWifiPlan && !simWifiUp && t >= 5000) { simWifiUp = true; simWifiSince = simNow; }
    }
    prevE = e + 1;
    loop();
    simNow += 1;
    uint32_t sec = (uint32_t)(simNow - start) / 1000;
    if (sec != lastSec) {
      lastSec = sec;
      fprintf(tbl, "%4u %5d %4d %3d %-7s %4d %3d %3d %5d  %d %d %d %5d %5.1f %6.1f %5.1f %3d %s\n", sec, learning, demoActive, demoScene + 1,
              LEVEL_NAME[level], ventNeed, windowAngle, WINDOW_ANGLE[level], servoAngleFromDuty(), pinOut[PIN_LED_GREEN], pinOut[PIN_LED_AMBER],
              pinOut[PIN_LED_RED], beepStarts, input.pm25, input.pmSoon, input.humidity, (int)input.occupied, reason);
    }
  }
  fclose(tbl);
  fclose(serialLog);

  FILE *ff = fopen(("out/" + sc + ".frames.bin").c_str(), "wb");
  for (auto &f : frames) { uint32_t t = f.first - start; fwrite(&t, 4, 1, ff); fwrite(f.second.data(), 1, 8192, ff); }
  fclose(ff);

  printf("beep starts at:");
  for (auto b : beepTimes) printf(" %.1f", (b - start) / 1000.0);
  printf("\nuploads=%d", simUploads);
  if (webStarted) printf("\nweb / %zu bytes %s\nweb /data %s", server.get("/").size(), server.lastType.c_str(), server.get("/data").c_str());
  printf("\nbaseline pm=%.1f temp=%.1f rh=%.1f  frames=%zu  i2c begins=%d\n", basePm, baseTemp, baseHumid, frames.size(), simI2cBegins);
  std::map<std::string, int> uniq;
  for (auto &w : warnings) uniq[w.substr(w.find(' ') + 1)]++;
  for (auto &u : uniq) printf("WARN x%d: %s\n", u.second, u.first.c_str());
  return 0;
}
