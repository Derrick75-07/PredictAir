#pragma once
#include "Arduino.h"
#define WIFI_STA 1
#define WL_CONNECTED 3
extern bool simWifiUp;
struct WiFiClient {};
struct WiFiClass {
  void mode(int) {}
  void begin(const char *, const char *) {}
  void disconnect() {}
  int status() { return simWifiUp ? WL_CONNECTED : 0; }
};
extern WiFiClass WiFi;
inline void configTzTime(const char *, const char *) {}
