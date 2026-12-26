#include "../FocusLink/Motion.h"
#include <cassert>
#include <cstdio>

// Deliberately no begin(), end() or reset() on this mock shared bus.
struct MockWire {
  uint8_t device = 0x6B, address = 0, reg = 0, ctrl7 = 0;
  int sent = 0, readIndex = 0, reads = 0, transactions = 0;
  bool connected = true, moving = false, badRead = false, disabled = false;
  int flatByte = -1;

  void beginTransmission(uint8_t addr) {
    assert(addr == 0x6A || addr == 0x6B);
    ++transactions;
    address = addr;
    sent = 0;
  }
  void write(uint8_t value) {
    if (sent++ == 0) reg = value;
    else {
      assert(address == device);
      if (reg == 8) ctrl7 = value;
      else assert((reg == 2 && value == 0x60) || (reg == 3 && value == 0x23));
    }
  }
  int endTransmission(bool stop = true) {
    assert(sent == (stop ? 2 : 1));
    return (connected && address == device) ? 0 : 1;
  }
  int requestFrom(uint8_t addr, uint8_t n, uint8_t stop) {
    assert(addr == device && stop && n == (reg == 0x35 ? 6 : 1));
    readIndex = 0;
    if (reg == 0x35) ++reads;
    return badRead ? n - 1 : n;
  }
  int read() {
    if (reg == 0) return 5;
    if (reg == 8) return disabled ? 0 : ctrl7;
    assert(reg == 0x35);
    if (flatByte >= 0) return flatByte;
    const int idx = readIndex++;
    if (idx == 5) return 16;  // z = 1 g
    if (idx == 1 && moving) return (reads % 2) ? 8 : 248; // x = +/-0.5 g
    return 0;
  }
};

struct Test {
  focuslink::Motion motion;
  MockWire bus;
  uint32_t now = UINT32_MAX - 500;
  void run(int ms, int period = 1) {
    for (int i = 0; i < ms; i += period) {
      const int previous = bus.transactions;
      motion.update(now, bus);
      assert(bus.transactions <= previous + 1);
      now += period;
    }
  }
  void invalid() {
    assert(!motion.motionValid && !motion.moving);
    assert(motion.samples == 0 && motion.activeSamples == 0);
  }
};

int main() {
  Test t;
  t.run(1000);
  t.invalid();
  t.run(100);
  assert(t.motion.motionValid && !t.motion.moving && t.motion.samples == 25);
  assert(t.motion.online() && t.motion.stillWindows == 1 && !t.motion.errors);
  t.bus.moving = true;
  t.run(1100);
  assert(t.motion.moving && t.motion.activeSamples >= 20);
  assert(t.motion.movingWindows == 1 && t.motion.unknownWindows == 0);
  t.now += 500;
  t.bus.moving = false;
  t.run(1);
  t.invalid();
  t.run(1200);
  assert(t.motion.motionValid && !t.motion.moving);
  t.bus.connected = false;
  t.run(50);
  t.invalid();
  assert(!t.motion.online() && t.motion.errors == 1 && t.motion.movingWindows == 1);
  const int before = t.bus.transactions;
  t.bus.device = 0x6A;
  t.bus.connected = true;
  t.run(2800);
  assert(before == t.bus.transactions);
  t.run(1400);
  assert(t.motion.motionValid && t.motion.samples == 25);
  t.run(2200, 100); // sparse, but individual gaps below dropout threshold
  assert(!t.motion.motionValid && !t.motion.moving && t.motion.samples < 15);
  assert(t.motion.unknownWindows >= 1 && t.motion.online());
  t.bus.badRead = true;
  t.run(100);
  t.invalid();
  Test zero;
  zero.bus.flatByte = 0;
  zero.run(1200);
  zero.invalid();
  Test ff;
  ff.bus.flatByte = 255;
  ff.run(1200);
  ff.invalid();
  Test disabled;
  disabled.bus.disabled = true;
  disabled.run(2000);
  assert(disabled.bus.reads == 0);
  disabled.invalid();
  std::puts("Motion tests passed.");
}
