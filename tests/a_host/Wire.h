#pragma once
#include <cstdint>
#include <cassert>

struct HostBus {
  bool begins = true, connected = true;
  uint8_t reg = 0, arg = 0, index = 0, addr = 0;
  bool begin(int sda, int scl, int hz) {
    assert(sda == 17 && scl == 18 && hz == 100000);
    return begins;
  }
  void setTimeOut(int) {}
  void beginTransmission(uint8_t a) { addr = a; arg = 0; }
  void write(uint8_t v) { if (!arg++) reg = v; }
  int endTransmission(bool = true) { return connected && addr == 0x6A ? 0 : 1; }
  int requestFrom(uint8_t, uint8_t n, uint8_t) { index = 0; return n; }
  int read() {
    if (reg == 0x00) return 5;
    if (reg == 0x08) return 1;
    assert(reg == 0x35);
    return ++index == 6 ? 16 : 0;
  }
};
static HostBus Wire, Wire1;
