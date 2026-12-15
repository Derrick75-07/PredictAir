#pragma once
#include "Arduino.h"
#include <map>
// Records the pages the firmware registers, so the test can ask for them
struct WebServer {
  std::map<std::string, void (*)()> pages;
  std::string lastType, lastBody;
  int lastCode = 0;
  WebServer(int) {}
  void on(const char *path, void (*handler)()) { pages[path] = handler; }
  void begin() {}
  void handleClient() {}
  void send(int code, const char *type, const String &body) { lastCode = code; lastType = type; lastBody = body; }
  void send_P(int code, const char *type, const char *body) { lastCode = code; lastType = type; lastBody = body; }
  std::string get(const char *path) { lastBody = ""; if (pages.count(path)) pages[path](); return lastBody; }
};
