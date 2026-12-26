#include "../FocusLink/Optical.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using focuslink::Ppg;
using focuslink::Environment;

static void signal(Ppg &ppg, uint32_t &ms, bool legacy, int n, float rate,
                   float ratio = 0.6f, float depth = 0.018f) {
  const int scale = legacy ? 1 : 4;
  for (int i = 0; i < n; ++i, ms += 10) {
    const double phase = i * (6.28318530718 / 6000) * rate;
    const double wave = depth * (sin(phase) + 0.15 * sin(2 * phase));
    const double noise = ((i * 11) % 17 - 8) * 0.4;
    ppg.sample(ms, static_cast<uint32_t>(scale * (18000 * (1 + ratio * wave) + noise)),
               static_cast<uint32_t>(scale * (24000 * (1 + wave) - noise)), legacy);
  }
}

static void invalid(const Ppg &p) {
  assert(!p.ppgValid && !p.pulseValid && !p.spo2Valid);
  assert(p.pulseRate == 0 && p.spo2 == 0);
}

static void checkPpg(bool legacy) {
  Ppg p;
  invalid(p);
  uint32_t ms = 0xfffffb00u; // crosses millis() rollover
  const int scale = legacy ? 1 : 4;
  for (float bpm : {48.f, 72.f, 93.f, 123.f, 180.f}) {
    p.reset();
    signal(p, ms, legacy, 500, bpm);
    assert(p.fingerPresent && p.ppgValid && p.pulseValid && p.spo2Valid);
    assert(fabs(p.pulseRate - bpm) < 2 && fabs(p.spo2 - 95) < 0.3f);
  }
  p.sample(ms, 20, 50, legacy);
  ms += 10;
  assert(!p.fingerPresent);
  invalid(p);
  signal(p, ms, legacy, 500, 80);
  assert(p.pulseValid);
  p.sample(ms, 65000 * scale, 20000 * scale, legacy);
  ms += 10;
  invalid(p);
  signal(p, ms, legacy, 500, 80);
  assert(p.pulseValid);
  ms += 10;  // one skipped sample
  signal(p, ms, legacy, 100, 80);
  invalid(p);
  signal(p, ms, legacy, 500, 80);
  assert(p.pulseValid);
  for (int i = 0; i < 120; ++i, ms += 10)
    p.sample(ms, 18000 * scale, 24000 * scale, legacy);
  invalid(p);
  signal(p, ms, legacy, 500, 80);
  assert(p.pulseValid);
  signal(p, ms, legacy, 500, 80, 0.6f, 0.00005f); // weak AC
  invalid(p);
  signal(p, ms, legacy, 500, 80, -0.6f);          // inverted channel
  invalid(p);
  signal(p, ms, legacy, 500, 80, 1.9f);           // outside teaching range
  assert(p.pulseValid && !p.spo2Valid && p.spo2 == 0);
  signal(p, ms, !legacy, 100, 75);                // sensor type changed
  invalid(p);
  p.reset();
  assert(!p.fingerPresent);
  invalid(p);
}

static void checkEnvironment() {
  Environment env;
  uint32_t ms = 0xfffff000u;
  const auto feed = [&](int n, uint32_t red) {
    for (int i = 0; i < n; ++i, ms += 20) env.sample(ms, red);
  };
  feed(150, 0);
  assert(!env.environmentValid && !env.environmentAlert);
  feed(100, 1);   // near-dark nonzero baseline
  assert(env.environmentValid);
  feed(50, 2);
  assert(!env.environmentAlert);
  feed(20, 30);   // too brief
  assert(!env.environmentAlert);
  feed(10, 1);
  feed(30, 30);
  assert(env.environmentAlert);
  feed(25, 0);
  assert(!env.environmentValid && !env.environmentAlert && env.environment == 0);
  feed(99, 500);
  assert(!env.environmentValid);
  feed(1, 500);
  assert(env.environmentValid);
  feed(30, 750);
  assert(env.environmentAlert && fabs(env.environment - 50) < 0.01);
  feed(40, 600);
  assert(env.environmentAlert); // hysteresis
  feed(30, 510);
  assert(!env.environmentAlert);
  feed(30, 250);
  assert(env.environmentAlert && fabs(env.environment + 50) < 0.01);
  ms += 20;
  feed(1, 100);
  assert(!env.environmentValid && !env.environmentAlert);
  feed(99, 100);
  assert(env.environmentValid);
  feed(1, 262143);
  assert(!env.environmentValid);
  feed(100, 110);
  assert(env.environmentValid);
  env.reset();
  assert(!env.environmentValid && !env.environmentAlert && env.environment == 0);
}

int main() {
  checkPpg(false);
  checkPpg(true);
  checkEnvironment();
  puts("PASS optical: synthetic PPG 16/18-bit, quality and recovery, environment");
}
