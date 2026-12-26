#pragma once

#include <math.h>
#include <stdint.h>

namespace focuslink {

// MAX30100/102, 100 Hz per channel. Timestamp the samples, not the FIFO read.
// These quality checks and the uncalibrated SpO2 estimate are for teaching only.
class Ppg {
 public:
  bool fingerPresent = false, ppgValid = false;
  bool pulseValid = false, spo2Valid = false;
  float pulseRate = 0, spo2 = 0;

  void reset() {
    fingerPresent = false;
    clearResults();
    used = next = phase = refresh = 0;
    redSum = irSum = 0;
  }

  void sample(uint32_t ms, uint32_t red, uint32_t ir, bool is30100) {
    const uint32_t dt = ms - last;
    if (fingerPresent && (dt < 5 || dt > 15 || oldChip != is30100)) reset();
    last = ms;
    oldChip = is30100;
    // Normalize to the 16-bit scale before applying the bench thresholds.
    const uint32_t scale = is30100 ? 1u : 4u;
    if (ir < 2000 * scale || red < 400 * scale ||
        ir >= 64500 * scale || red >= 64500 * scale) {
      reset();
      return;
    }
    fingerPresent = true; // DC contact candidate, not proof of a pulse
    redSum += red;
    irSum += ir;
    if (++phase != 4) return;
    phase = 0;
    r[next] = redSum / (4.0f * scale);
    x[next] = irSum / (4.0f * scale);
    redSum = irSum = 0;
    next = (next + 1) % N;
    if (used < N) ++used;
    // Never carry a previous reading across a flat or very weak final second.
    if (used >= Hz && (!recentAC(x) || !recentAC(r))) {
      clearResults();
      return;
    }
    if (used == N && ++refresh >= 5) {
      refresh = 0;
      calculate();
    }
  }

 private:
  enum { Hz = 25, N = 4 * Hz };
  float r[N], x[N];
  uint32_t redSum = 0, irSum = 0, last = 0;
  int used = 0, next = 0, phase = 0, refresh = 0;
  bool oldChip = false;

  void clearResults() {
    ppgValid = pulseValid = spo2Valid = false;
    pulseRate = spo2 = 0;
  }

  bool recentAC(const float *signal) const {
    float low = signal[(next + N - 1) % N], high = low;
    for (int i = 2; i <= Hz; ++i) {
      const float s = signal[(next + N - i) % N];
      if (s < low) low = s;
      if (s > high) high = s;
    }
    return high - low >= 4 && high - low >= high * 0.0005f;
  }

  // Subtract a least-squares straight line, return fractional RMS amplitude.
  float detrend(const float *signal, float *ac) const {
    float sum = 0, slope = 0;
    const float mid = (N - 1) * 0.5f;
    for (int i = 0; i < N; ++i) {
      ac[i] = signal[(next + i) % N];
      sum += ac[i];
      slope += (i - mid) * ac[i];
    }
    const float mean = sum / N;
    slope *= 12.0f / (N * (N * N - 1));
    float energy = 0;
    for (int i = 0; i < N; ++i) {
      ac[i] -= mean + slope * (i - mid);
      energy += ac[i] * ac[i];
    }
    return sqrtf(energy / N) / mean;
  }

  static float correlation(const float *a, const float *b, int length) {
    float aa = 0, bb = 0, ab = 0;
    for (int i = 0; i < length; ++i) {
      aa += a[i] * a[i];
      bb += b[i] * b[i];
      ab += a[i] * b[i];
    }
    return aa > 0 && bb > 0 ? ab / sqrtf(aa * bb) : 0;
  }

  void calculate() {
    clearResults();
    float red[N], ir[N];
    const float ar = detrend(r, red), ai = detrend(x, ir);
    if (ai < 0.0005f || ar < 0.0002f || ai > 0.10f || ar > 0.10f ||
        correlation(red, ir, N) < 0.75f) return;
    // Pick the first strong local autocorrelation peak, not a later multiple.
    float rho[40], best = 0;
    for (int k = 6; k <= 39; ++k) {
      rho[k] = correlation(ir, ir + k, N - k);
      if (rho[k] > best) best = rho[k];
    }
    for (int k = 7; k <= 38; ++k) {
      if (rho[k] < 0.65f || rho[k] < best * 0.85f ||
          rho[k] <= rho[k - 1] || rho[k] < rho[k + 1]) continue;
      const float shift = 0.5f * (rho[k - 1] - rho[k + 1]) /
                          (rho[k - 1] - 2 * rho[k] + rho[k + 1]);
      const float rate = 60.0f * Hz / (k + shift);
      if (rate < 39 || rate > 205) return;
      pulseRate = rate;
      ppgValid = pulseValid = true;
      // Teaching approximation only. The Measurement, Instrumentation and
      // Sensors Handbook, eq. 78.13. Do not clamp invalid ratios into range.
      const float estimate = 110.0f - 25.0f * ar / ai;
      if (estimate >= 70 && estimate <= 100) {
        spo2 = estimate;
        spo2Valid = true;
      }
      return;
    }
  }
};

// MAX30105 red-only, 50 Hz. Relative optical response, NOT PM2.5 or smoke.
// Establish a fresh two-second reference after a gap or a deliberate reset.
class Environment {
 public:
  bool environmentValid = false, environmentAlert = false;
  float environment = 0;

  void reset() {
    environmentValid = environmentAlert = false;
    environment = baseline = 0;
    sum = count = zeroRun = changeCount = 0;
    timed = false;
  }

  void sample(uint32_t ms, uint32_t red) {
    const uint32_t dt = ms - last;
    if (timed && (dt < 10 || dt > 30)) reset();
    last = ms;
    timed = true;
    if (red == 0) ++zeroRun;
    else zeroRun = 0;
    if (red >= 262143 || zeroRun >= 25) {
      reset();
      return;
    }
    sum += red;
    ++count;
    if (!environmentValid) {
      if (count < 100) return;
      baseline = sum / 100.0f;
      sum = count = 0;
      environmentValid = baseline > 0;
      return;
    }
    if (count < 10) return;
    const float delta = sum / 10.0f - baseline;
    sum = count = 0;
    environment = 100.0f * delta / baseline;
    // Hysteresis plus absolute noise floors for near-dark backgrounds.
    const bool flip = environmentAlert
        ? (fabsf(environment) < 15 || fabsf(delta) < 4)
        : (fabsf(environment) >= 30 && fabsf(delta) >= 8);
    changeCount = flip ? changeCount + 1 : 0;
    if (changeCount >= 3) {
      environmentAlert = !environmentAlert;
      changeCount = 0;
    }
  }

 private:
  uint32_t last = 0, sum = 0;
  int count = 0, zeroRun = 0, changeCount = 0;
  bool timed = false;
  float baseline = 0;
};

}  // namespace focuslink
