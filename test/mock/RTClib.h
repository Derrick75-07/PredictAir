#pragma once
#include "Arduino.h"
extern bool simRtcPresent;
class DateTime {
  uint32_t s;
public:
  DateTime(uint32_t t = 0) : s(t) {}
  DateTime(const __FlashStringHelper *, const __FlashStringHelper *) : s(10 * 3600 + 15 * 60) {}
  DateTime(int, int, int, int h, int m, int sec) : s(h * 3600 + m * 60 + sec) {}
  int hour() const { return s / 3600 % 24; }
  int minute() const { return s / 60 % 60; }
  int second() const { return s % 60; }
  uint32_t secs() const { return s; }
  uint32_t unixtime() const { return s; }
  int day() const { return 1; } int month() const { return 1; } int year() const { return 2026; }
};
class RTC_DS3231 {
  uint32_t base = 21 * 3600 + 45 * 60;
public:
  bool begin() { return simRtcPresent; }
  bool lostPower() { return false; }
  void adjust(const DateTime &d) { base = d.secs() - simNow / 1000; }
  float getTemperature() { return 21.5; }
  DateTime now() { return DateTime(base + simNow / 1000); }
};
