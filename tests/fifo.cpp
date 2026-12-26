#include "../FocusLink/MaxFifo.h"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <deque>

using focuslink::MaxFifo;

// Model register access, FIFO wrap and the three different sample layouts.
struct Mock {
  Mock(uint8_t id, bool one = false) : id(id), single(one) {}
  uint8_t id;
  bool single, connected = true, stuckReset = false, badMode = false;
  bool failFifo = false, failWrite = false;
  uint8_t regs[256] = {};
  uint8_t rp = 0, overflow = 0;
  unsigned accesses = 0, maxBurst = 0;
  std::deque<uint8_t> fifo;

  uint8_t mask() const { return id == 0x11 ? 15 : 31; }
  int width() const { return id == 0x11 ? 4 : (single ? 3 : 6); }
  uint8_t mode() const { return id == 0x11 ? 6 : 9; }
  void put(uint32_t v, bool wide) {
    if (wide) fifo.push_back(uint8_t(0xFC | (v >> 16))); // ignore spare bits
    fifo.push_back(uint8_t(v >> 8));
    fifo.push_back(uint8_t(v));
  }
  void push(uint32_t red, uint32_t ir = 0) {
    if (id == 0x11) {
      put(ir, false);
      put(red, false);
    } else {
      put(red, true);
      if (!single) put(ir, true);
    }
  }
  bool write(uint8_t addr, uint8_t value) {
    ++accesses;
    if (!connected || failWrite) return false;
    regs[addr] = value;
    if (addr == mode() && value == 0x40) {
      fifo.clear();
      rp = overflow = 0;
      memset(regs, 0, sizeof(regs));
      if (stuckReset) regs[addr] = value;
    }
    return true;
  }
  bool read(uint8_t addr, uint8_t *dest, uint8_t n) {
    ++accesses;
    if (!connected) return false;
    const uint8_t ptr = id == 0x11 ? 2 : 4;
    if (addr == 255 && n == 1) {
      dest[0] = id;
    } else if (addr == mode() && n == 1) {
      dest[0] = badMode ? 0 : regs[addr];
    } else if (addr == ptr && n == 3) {
      dest[0] = (rp + fifo.size() / width()) & mask();
      dest[1] = overflow;
      dest[2] = rp;
    } else if (addr == ptr + 3) {
      if (failFifo) return false;
      assert(n <= 24 && n > 0 && n % width() == 0 && n <= fifo.size());
      if (n > maxBurst) maxBurst = n;
      for (int i = 0; i < n; ++i) {
        dest[i] = fifo.front();
        fifo.pop_front();
      }
      rp = (rp + n / width()) & mask();
      overflow = 0;
    } else {
      assert(false);
    }
    return true;
  }
};

static void start(MaxFifo &s, Mock &m, uint32_t &ms) {
  for (int i = 0; !s.online && i < 200; ++i) s.update(ms += 5, m);
  assert(s.online && s.partId == m.id);
  if (m.id == 0x11) {
    assert(m.regs[6] == 3 && m.regs[7] == 0x47 && m.regs[9] == 0x33);
  } else {
    assert(m.regs[8] == 0 && m.regs[9] == (m.single ? 2 : 3));
    assert(m.regs[10] == (m.single ? 0x23 : 0x27));
    assert(m.regs[12] > 0 && (m.single ? !m.regs[13] : m.regs[13] > 0));
  }
}

static void rawAndTiming(uint8_t id, bool single) {
  uint32_t ms = 0xffffffb0u;
  MaxFifo s(single);
  Mock m(id, single);
  start(s, m, ms);
  const uint32_t red = id == 0x11 ? 0x8abc : 0x18abc;
  const uint32_t ir = id == 0x11 ? 0x9811 : 0x29811;
  m.rp = m.mask() - 1;
  for (int i = 0; i < 10; ++i) m.push(red + i, ir + i);
  s.update(ms += 100, m);
  assert(s.samples == unsigned(24 / m.width()) && m.maxBurst == 24);
  for (int i = 0; i < 2 && !m.fifo.empty(); ++i) s.update(ms += 3, m);
  assert(m.fifo.empty() && s.samples == 10 && s.errors == 0);
  assert(s.red == red + 9 && s.ir == (single ? 0 : ir + 9));
  const uint32_t last = ms;
  assert(s.lastSampleMs == last);
  s.update(ms += 50, m);
  assert(s.online && s.lastSampleMs == last);
  s.update(ms += 300, m);
  assert(!s.online && !s.red && !s.ir && s.errors == 1 && s.lastSampleMs == last);
  start(s, m, ms);
  m.push(10, 20);
  m.failFifo = true;
  s.update(ms += 50, m);
  assert(!s.online && s.errors == 2 && s.samples == 10);
  m.failFifo = false;
  start(s, m, ms);
  for (int i = 0; i < m.mask(); ++i) m.push(10, 20);
  s.update(ms += 50, m);
  assert(!s.online && s.errors == 3);
}

static void pulseRecovery(uint8_t id) {
  MaxFifo s(false);
  Mock m(id);
  uint32_t ms = 0xfffff900u;
  start(s, m, ms);
  for (int pass = 0; pass < 2; ++pass) {
    // 100 Hz samples in bursts, while the application calls every 5 ms.
    for (int i = 0; i < 500; ++i) {
      const double x = sin(i * 6.28318530718 / 80.0);
      const int scale = id == 0x11 ? 1 : 4;
      m.push(uint32_t((20000 + 240*x) * scale), uint32_t((25000 + 500*x) * scale));
      s.update(ms += 5, m);
      s.update(ms += 5, m);
    }
    assert(s.samples == 500u * (pass + 1) && s.ppg.ppgValid && s.ppg.spo2Valid);
    assert(fabs(s.ppg.pulseRate - 75) < 1 && fabs(s.ppg.spo2 - 95) < 0.2);
    if (!pass) m.overflow = 1;
    else m.connected = false;
    s.update(ms += 25, m);
    assert(!s.online && !s.ppg.fingerPresent && !s.ppg.ppgValid);
    assert(!s.ppg.spo2Valid && !s.ppg.pulseValid && s.errors == unsigned(pass + 1));
    if (!pass) start(s, m, ms);
  }
}

static void opticalChange() {
  MaxFifo s(true);
  Mock m(0x15, true);
  uint32_t ms = 0;
  start(s, m, ms);
  for (int i = 0; i < 130; ++i) {
    m.push(i < 100 ? 100 : 150);
    for (int j = 0; j < 4; ++j) s.update(ms += 5, m);
  }
  assert(s.samples == 130 && s.env.environmentValid && s.env.environmentAlert);
  assert(!s.ir && s.env.environment == 50);
  m.overflow = 1;
  s.update(ms += 40, m);
  assert(!s.online && !s.env.environmentAlert && !s.env.environmentValid);
}

static void failures() {
  uint32_t ms = 0;
  MaxFifo s(true);
  Mock m(0x11, true); // invalid on purple bus
  s.update(ms, m);
  assert(!s.online && s.errors == 1 && m.accesses == 1 && s.partId == 0x11);
  for (int i = 0; i < 100; ++i) s.update(ms += 5, m);
  assert(m.accesses == 1); // no retry storm
  m.id = 0x15;
  m.stuckReset = true;
  for (int i = 0; i < 100; ++i) s.update(ms += 5, m);
  assert(!s.online && s.errors == 2);
  m.stuckReset = false;
  m.failWrite = true;
  s.update(ms += 800, m);
  assert(!s.online && s.errors == 3);
  m.failWrite = false;
  m.badMode = true;
  s.update(ms += 800, m);
  for (int i = 0; i < 40; ++i) s.update(ms += 5, m);
  assert(!s.online && s.errors == 4);
  m.badMode = false;
  start(s, m, ms);
  assert(s.samples == 0 && !s.env.environmentValid);
  s.update(ms += 350, m);
  assert(s.errors == 5 && !s.online);
}

int main() {
  rawAndTiming(0x11, false);
  rawAndTiming(0x15, false);
  rawAndTiming(0x15, true);
  pulseRecovery(0x11);
  pulseRecovery(0x15);
  opticalChange();
  failures();
  puts("PASS FIFO: MAX30100/102/105 setup, bursts, wrapping, faults and recovery");
}
