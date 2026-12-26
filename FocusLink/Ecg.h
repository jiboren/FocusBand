#pragma once

#include <math.h>
#include <stdint.h>

namespace focuslink {

// Single-channel, 12-bit ADC, 250 Hz. Counts and timings are prototype
// quality gates, not medical criteria. Call reset() when changing subjects.
class Ecg {
 public:
  enum { kPeriodMs = 4 };
  static bool clipped(uint16_t adc) { return adc <= 32 || adc >= 4063; }
  int16_t filtered = 0;  // DC-removed display signal, in ADC counts.
  bool ecgValid = false;
  bool heartRateValid = false;
  bool hrvValid = false;
  uint16_t rrMs = 0;
  float heartRate = 0.0f;  // bpm
  float hrv = 0.0f;        // RMSSD, ms

  void reset() {
    ready_ = false;
    filtered = 0;
    clearBeats();
  }

  void sample(uint32_t ms, uint16_t adc, bool leadsOff) {
    if (leadsOff || clipped(adc)) {
      reset();
      return;
    }
    // Unsigned subtraction also handles the millis() wrap.
    if (!ready_ || ms - previousMs_ >= 2 * kPeriodMs || ms == previousMs_) {
      seed(ms, adc);
      return;
    }
    previousMs_ = ms;

    // Median of three removes isolated one-sample spikes. A 5-point
    // moving average has a zero at 50 Hz at the target sample rate.
    uint16_t x = median(adc, last_, older_);
    older_ = last_;
    last_ = adc;
    sum_ += int(x) - box_[index_];
    box_[index_] = x;
    index_ = (index_ + 1) % 5;
    const float smooth = sum_ * 0.2f;
    dc_ += 0.013f * (smooth - dc_);
    filtered = int16_t(smooth - dc_);
    // A separate high-pass path (~4 Hz) suppresses drift and broad T
    // waves. Use absolute magnitude to tolerate an inverted lead pair.
    slow_ += 0.10f * (smooth - slow_);
    const float magnitude = fabsf(smooth - slow_);
    noise_ += 0.012f * (magnitude - noise_);
    roughness_ += 0.025f * (fabsf(adc - smooth) - roughness_);
    if (roughness_ > 125.0f) {
      clearBeats();
      warmStart_ = ms;
      return;
    }
    if (ms - warmStart_ < 400) return;
    if (haveBeat_ && ms - lastBeat_ > kLongest + 100) clearBeats();
    if (searching_) {
      if (magnitude > peak_) {
        peak_ = magnitude;
        peakMs_ = ms;
      }
      if (ms - searchStart_ >= 84) {
        searching_ = false;
        acceptPeak(peakMs_, peak_);
      }
      return;
    }
    if (haveBeat_ && ms - lastBeat_ < 264) return;
    const float threshold = fmaxf(18.0f, fmaxf(4.0f * noise_, 0.45f * reference_));
    if (magnitude >= threshold) {
      peak_ = magnitude;
      peakMs_ = searchStart_ = ms;
      searching_ = true;
    }
  }

 private:
  enum { kShortest = 320, kLongest = 1650, kWindow = 30000,
         kCapacity = kWindow / kShortest + 3 };
  bool ready_ = false, searching_ = false, haveBeat_ = false;
  uint32_t previousMs_ = 0, warmStart_ = 0, lastBeat_ = 0;
  uint32_t peakMs_ = 0, searchStart_ = 0;
  uint16_t last_ = 0, older_ = 0, box_[5] = {};
  int sum_ = 0, index_ = 0;
  float dc_ = 0, slow_ = 0, noise_ = 0, roughness_ = 0;
  float peak_ = 0, reference_ = 0, meanInterval_ = 0;
  uint16_t intervals_[kCapacity] = {};
  int oldest_ = 0, count_ = 0;
  uint32_t span_ = 0;

  static uint16_t median(uint16_t a, uint16_t b, uint16_t c) {
    if (a > b) { const uint16_t tmp = a; a = b; b = tmp; }
    return c < a ? a : (c > b ? b : c);
  }

  void clearBeats() {
    searching_ = haveBeat_ = ecgValid = heartRateValid = hrvValid = false;
    reference_ = meanInterval_ = heartRate = hrv = 0.0f;
    oldest_ = count_ = 0;
    span_ = rrMs = 0;
  }

  void seed(uint32_t ms, uint16_t adc) {
    reset();
    ready_ = true;
    warmStart_ = previousMs_ = ms;
    dc_ = slow_ = adc;
    last_ = older_ = adc;
    noise_ = roughness_ = 0;
    for (int i = 0; i < 5; ++i) box_[i] = adc;
    index_ = 0;
    sum_ = 5 * int(adc);
  }

  void acceptPeak(uint32_t ms, float amplitude) {
    if (haveBeat_) {
      const uint32_t interval = ms - lastBeat_;
      // A suspect beat breaks adjacency. Never impute or bridge a gap.
      if (interval < kShortest || interval > kLongest ||
          (count_ && fabsf(float(interval) - meanInterval_) > 0.32f * meanInterval_) ||
          amplitude > 2.8f * reference_) {
        clearBeats();
      } else {
        rrMs = uint16_t(interval);
        ecgValid = true;
        meanInterval_ = count_ ? meanInterval_ * 0.75f + rrMs * 0.25f : rrMs;
        appendInterval(rrMs);
        if (count_ >= 2) {
          heartRate = 60000.0f / meanInterval_;
          heartRateValid = true;
        }
      }
    }
    reference_ = haveBeat_ ? 0.8f * reference_ + 0.2f * amplitude : amplitude;
    lastBeat_ = ms;
    haveBeat_ = true;
  }

  void appendInterval(uint16_t rr) {
    intervals_[(oldest_ + count_) % kCapacity] = rr;
    span_ += rr;
    ++count_;
    // Keep the shortest sequence of complete intervals spanning >=30 s.
    // At most 95 intervals are scanned, once per accepted heartbeat.
    while (span_ - intervals_[oldest_] >= kWindow) {
      span_ -= intervals_[oldest_];
      oldest_ = (oldest_ + 1) % kCapacity;
      --count_;
    }
    if (span_ < kWindow || count_ < 17) return;
    uint32_t energy = 0;
    for (int i = 1; i < count_; ++i) {
      const int delta = int(intervals_[(oldest_ + i) % kCapacity]) -
                        int(intervals_[(oldest_ + i - 1) % kCapacity]);
      energy += uint32_t(delta * delta);
    }
    hrv = sqrtf(float(energy) / (count_ - 1));
    hrvValid = true;  // A perfectly regular test signal may yield 0 ms.
  }
};

}  // namespace focuslink
