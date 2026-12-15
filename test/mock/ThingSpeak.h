#pragma once
#include "Arduino.h"
#include "WiFi.h"
extern int simUploads, simUploadCode;
struct ThingSpeakClass {
  float fields[9];
  void begin(WiFiClient &) {}
  void setField(unsigned int f, float v) { fields[f] = v; }
  void setField(unsigned int f, int v) { fields[f] = v; }
  int writeFields(unsigned long, const char *) { simDelay(300); if (simUploadCode == 200) simUploads++; return simUploadCode; }
};
extern ThingSpeakClass ThingSpeak;
