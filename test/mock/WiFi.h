#pragma once
#include "Arduino.h"
#define WIFI_STA 1
#define WL_CONNECTED 3
struct IPAddressMock { String toString() const { return "192.168.0.10"; } };
struct WiFiClass { void mode(int) {} void begin(const char *, const char *) {} void disconnect() {} int status() { return 0; } IPAddressMock localIP() { return {}; } };
extern WiFiClass WiFi;
inline void configTzTime(const char *, const char *) {}
inline bool getLocalTime(struct tm *, int) { return false; }
inline IPAddressMock wifiLocalIp() { return {}; }
