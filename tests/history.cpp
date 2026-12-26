#include "../FocusLink/EcgHistory.h"
#include <cassert>
#include <cstdio>
int main() {
  focuslink::EcgHistory<4> ring;
  uint32_t screen = 0, web = 0;
  EcgSample samples[8];
  assert(!ring.read(web, samples, 8));
  for (unsigned i = 0; i < 3; ++i)
    ring.append({0, i * 4, uint16_t(2010+i), -10, true, false});
  assert(ring.read(screen, samples, 2) == 2 && screen == 2);
  assert(ring.read(web, samples, 0) == 0 && web == 0);
  assert(ring.read(web, nullptr, 1) == 0 && web == 0);
  assert(ring.read(web, samples, 8) == 3 && samples[0].sequence == 1);
  assert(ring.read(screen, samples, 2) == 1 && samples[0].raw == 2012);
  assert(!ring.read(screen, samples, 8));
  for (unsigned i = 3; i < 9; ++i) {
    ring.append({0, i * 4, 2048, 5, i != 7, i == 7});
    assert(ring.read(screen, samples, 1) == 1 && samples[0].gap == (i == 7));
  }
  assert(ring.read(web, samples, 8) == 4 && samples[0].gap);
  assert(samples[0].sequence == 6 && samples[3].timestampMs == 32);
  assert(!samples[2].valid && samples[2].gap && !samples[3].gap);
  assert(web == screen && screen == 9);
  puts("ECG history: independent cursors and overwrite detection passed.");
}
