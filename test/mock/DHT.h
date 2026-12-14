#pragma once
#include "Arduino.h"
#define DHT11 11
extern bool simDhtPresent;
extern float simTemp, simRh;
class DHT {
public:
  DHT(int, int) {}
  void begin() {}
  float readHumidity() { simDelay(25); return simDhtPresent ? std::round(simRh) : NAN; }
  float readTemperature() { return simDhtPresent ? std::round(simTemp * 10) / 10 : NAN; }
};
