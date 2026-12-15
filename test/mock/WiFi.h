#pragma once
#include "Arduino.h"
#define WIFI_STA 1
#define WIFI_AP_STA 3
#define WL_CONNECTED 3
extern bool simWifiUp;
struct WiFiClient {};
struct IPAddress { String toString() const { return "192.168.137.42"; } };
struct WiFiClass {
  IPAddress localIP() { return IPAddress(); }
  IPAddress softAPIP() { return IPAddress(); }
  bool softAP(const char *, const char *) { return true; }
  void mode(int) {}
  void begin(const char *, const char *) {}
  void disconnect() {}
  int status() { return simWifiUp ? WL_CONNECTED : 0; }
};
extern WiFiClass WiFi;
inline void configTzTime(const char *, const char *) {}
