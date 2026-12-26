// g++ -std=c++11 -Wall -Wextra tests/ecg.cpp -o /tmp/test_ecg
#include "../FocusLink/Ecg.h"
#include <cassert>
#include <cstdio>
#include <cmath>

using focuslink::Ecg;

// Synthetic signal only. Alternating RR intervals a and b should produce
// RMSSD = |a-b|. Add a small Q, S and a broad T wave before testing noise.
static uint32_t feed(Ecg &ecg, uint32_t start, int duration, int a = 800,
                     int b = 800, bool inverted = false, bool noisy = false) {
  int beat = 500, sequence = 0;
  for (int t = 0; t < duration; t += 4) {
    if (t >= beat + 305) beat += (sequence++ % 2 == 0) ? a : b;
    const auto wave = [=](float center, float width) {
      const float x = (t - beat - center) / width;
      return std::exp(-0.5f * x * x);
    };
    float v = 530 * wave(0, 12) - 90 * wave(-26, 8) -
              145 * wave(26, 10) + 140 * wave(220, 42);
    if (inverted) v = -v;
    if (noisy) v += 120 * std::sin(t * 0.0015f) + 35 * std::sin(t * 0.31415927f);
    ecg.sample(start + t, uint16_t(2048 + v), false);
  }
  return start + duration;
}

static void cleared(const Ecg &ecg) {
  assert(!ecg.ecgValid && !ecg.heartRateValid && !ecg.hrvValid);
  assert(ecg.rrMs == 0 && ecg.heartRate == 0 && ecg.hrv == 0);
}

int main() {
  Ecg ecg;
  cleared(ecg);
  feed(ecg, 0, 15000);
  assert(ecg.ecgValid && ecg.heartRateValid && !ecg.hrvValid);
  assert(ecg.rrMs == 800 && std::fabs(ecg.heartRate - 75) < 0.1f);
  ecg.reset();
  uint32_t ms = feed(ecg, 0, 64000);
  assert(ecg.hrvValid && ecg.hrv == 0);
  ecg.sample(ms, 2048, true);
  cleared(ecg);
  ms = feed(ecg, ms + 4, 64000, 800, 840, true, true);
  assert(ecg.hrvValid && std::fabs(ecg.hrv - 40) < 3);
  std::printf("Alternating 800/840 ms, inverted + noise: RMSSD %.2f ms\n", ecg.hrv);
  ecg.sample(ms + 500, 2048, false);
  cleared(ecg);
  ms = feed(ecg, ms + 504, 12000);
  assert(ecg.heartRateValid && !ecg.hrvValid);
  ecg.sample(ms, 4095, false);
  cleared(ecg);
  ms = feed(ecg, ms + 4, 40000);
  assert(ecg.hrvValid);
  // One missing 4 ms sample must break the run even in the standalone filter.
  ecg.sample(ms + 4, 2048, false);
  cleared(ecg);
  ms = feed(ecg, ms + 8, 20000);
  assert(ecg.heartRateValid && !ecg.hrvValid);
  for (int i = 0; i < 2000; i += 4) ecg.sample(ms + i, 2048, false);
  cleared(ecg);
  ecg.reset();
  ms = feed(ecg, UINT32_MAX - 9600, 120000, 400, 400);
  assert(ecg.hrvValid && std::fabs(ecg.heartRate - 150) < 0.1f);
  ecg.sample(ms, 1, false);
  cleared(ecg);
  ecg.reset();
  feed(ecg, 0, 45000, 540, 1180);
  assert(!ecg.heartRateValid && !ecg.hrvValid);
  ecg.reset();
  for (int t = 0; t < 45000; t += 4)
    ecg.sample(t, (t % 8) ? 2500 : 1500, false);
  cleared(ecg);
  std::puts("ECG tests passed.");
}
