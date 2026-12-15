#pragma once
#include <cstdint>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdarg>
#include <algorithm>
#include <string>
#include <vector>
#include <cstdlib>
#include <ctime>
using std::min;
using std::max;
using std::isnan;
typedef uint8_t byte;

#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define INPUT_PULLDOWN 3
#define constrain(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))

class __FlashStringHelper;
#define F(s) (reinterpret_cast<const __FlashStringHelper *>(s))

// ---- simulation state --------------------------------------------------------
extern uint32_t simNow;
extern int pinOut[40];
extern int pinIn[40];
extern int pinMode_[40];
inline uint32_t millis() { return simNow; }
void simDelay(uint32_t ms);
inline void delay(uint32_t ms) { simDelay(ms); }
inline void pinMode(int p, int m) { pinMode_[p] = m; }
void simDigitalWrite(int p, int v);
inline void digitalWrite(int p, int v) { simDigitalWrite(p, v); }
inline int digitalRead(int p) { return pinIn[p]; }

// LEDC (arduino-esp32 3.x behaviour: channel = lowest free, timer = (channel / 2) % 4)
struct LedcChannel { int pin = -1; uint32_t res = 0; };
extern LedcChannel ledcCh[16];
extern uint32_t ledcTimerFreq[4], ledcTimerRes[4];
extern uint32_t ledcDuty[40];
bool ledcAttachChannel(uint8_t pin, uint32_t freq, uint8_t res, uint8_t ch);
bool ledcAttach(uint8_t pin, uint32_t freq, uint8_t res);
void ledcWrite(uint8_t pin, uint32_t duty);
uint32_t ledcPinFreq(int pin);

class Print {
public:
  virtual void writeChar(char c) = 0;
  virtual ~Print() {}
  size_t print(const char *s) { while (*s) writeChar(*s++); return 0; }
  size_t print(const std::string &s) { return print(s.c_str()); }
  size_t print(char c) { writeChar(c); return 1; }
  size_t print(int v) { char b[16]; snprintf(b, 16, "%d", v); return print(b); }
  size_t print(long v) { char b[24]; snprintf(b, 24, "%ld", v); return print(b); }
  size_t print(unsigned v) { char b[16]; snprintf(b, 16, "%u", v); return print(b); }
  size_t print(unsigned long v) { char b[24]; snprintf(b, 24, "%lu", v); return print(b); }
  size_t print(double v, int d = 2) { char b[32]; snprintf(b, 32, "%.*f", d, v); return print(b); }
  template <typename T> size_t println(T v) { print(v); return print("\n"); }
  size_t println() { return print("\n"); }
  size_t printf(const char *fmt, ...) __attribute__((format(printf, 2, 3))) {
    char b[256]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); return print(b);
  }
};

class SerialClass : public Print {
public:
  std::string line;
  void begin(long) {}
  void writeChar(char c) override;
};
extern SerialClass Serial;

extern bool simWifiUp;
extern uint32_t simWifiSince;
inline bool getLocalTime(struct tm *t, int) {           // clock set once Wi-Fi has been up
  if (!simWifiUp) return false;
  uint32_t s = 18 * 3600 + 30 * 60 + (simNow - simWifiSince) / 1000;
  memset(t, 0, sizeof(*t)); t->tm_hour = s / 3600 % 24; t->tm_min = s / 60 % 60; t->tm_sec = s % 60;
  return true;
}

class String : public std::string {
public:
  String() {}
  String(const char *s) : std::string(s) {}
  String(const std::string &s) : std::string(s) {}
  String(int v) : std::string(std::to_string(v)) {}
  String(unsigned long v) : std::string(std::to_string(v)) {}
  String(double v, int d) { char b[32]; snprintf(b, 32, "%.*f", d, v); assign(b); }
  long toInt() const { return atol(c_str()); }
  String &operator+=(const char *s) { append(s); return *this; }
  String &operator+=(const std::string &s) { append(s); return *this; }
  String &operator+=(int v) { append(std::to_string(v)); return *this; }
};
#define PROGMEM
