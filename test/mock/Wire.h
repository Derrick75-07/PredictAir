#pragma once
#include "Arduino.h"
extern bool i2cPresent[128];
extern float simPm25, simPm10;
extern bool simPmGarbage;
extern uint8_t simPmStatus;
extern int simI2cWrites, simI2cBegins;
class TwoWire {
  uint8_t addr = 0, reg = 0, buf[32]; int n = 0, pos = 0;
public:
  bool begin(int = -1, int = -1, uint32_t = 0) { simI2cBegins++; return true; }
  void end() {}
  void setClock(uint32_t) {}
  void setTimeOut(uint16_t) {}
  void beginTransmission(uint8_t a) { addr = a; }
  size_t write(uint8_t v) { reg = v; simI2cWrites++; return 1; }
  uint8_t endTransmission(bool = true) { simDelay(1); return i2cPresent[addr] ? 0 : 2; }
  uint8_t requestFrom(uint8_t a, uint8_t q) {
    simDelay(2);
    if (!i2cPresent[a]) return 0;
    n = q; pos = 0;
    uint32_t v[3] = {(uint32_t)(simPm25 * 700), (uint32_t)(simPm25 * 1000), (uint32_t)(simPm10 * 1000)};
    if (simPmGarbage) v[1] = v[2] = 0xFFFFFFFF;
    for (int i = 0; i < 12; i++) buf[i] = (v[i / 4] >> (8 * (i % 4))) & 0xFF;
    if (reg == 0x26) buf[0] = simPmStatus;
    return q;
  }
  int read() { return pos < n ? buf[pos++] : -1; }
};
extern TwoWire Wire;
