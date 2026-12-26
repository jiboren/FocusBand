#pragma once

#include <stdint.h>

namespace focuslink {

// QMI8658, using BandLink's register settings and wrist-motion heuristic.
// Call update(millis(), Wire) only in loop(). The caller owns the shared
// GPIO6/7 bus, including initialisation, timeouts and touch-controller access.
class Motion {
 public:
  bool moving = false, motionValid = false;
  uint16_t samples = 0, activeSamples = 0;  // Last completed one-second window
  uint32_t errors = 0, lastSampleMs = 0;
  uint32_t stillWindows = 0, movingWindows = 0, unknownWindows = 0;
  bool online() const { return seeded_; }

  template<class Bus>
  void update(uint32_t ms, Bus &wire) {
    if (state_ == Retry) {
      if (ms - changed_ < 3000) return;
      state_ = Probe;
    }
    // At most one register transaction per call, including during setup.
    if (state_ != Run) {
      uint8_t value = 0;
      switch (state_) {
        case Probe:
          if (readReg(wire, 0x00, &value, 1) && value == 0x05) {
            state_ = Increment;
            return;
          }
          break;
        case Increment:
          if (writeReg(wire, 0x02, 0x60)) { state_ = Disable; return; }
          break;
        case Disable:
          if (writeReg(wire, 0x08, 0x00)) { state_ = Range; return; }
          break;
        case Range:
          if (writeReg(wire, 0x03, 0x23)) { state_ = Enable; return; } // +/-8 g
          break;
        case Enable:
          if (writeReg(wire, 0x08, 0x01)) {
            state_ = Check;
            changed_ = ms;
            return;
          }
          break;
        case Check:
          if (ms - changed_ < 30) return;
          if (readReg(wire, 0x08, &value, 1) && (value & 1)) {
            state_ = Run;
            return;
          }
          break;
        default: return;
      }
      if (addr_ == 0x6A) { addr_ = 0x6B; state_ = Probe; }
      else offline(ms);
      return;
    }

    if (seeded_ && ms - lastSampleMs >= 250) invalidate();
    if (!seeded_) {
      window_ = slot_ = ms;
    } else {
      const uint32_t elapsed = ms - slot_;
      if (elapsed < 40) return;
      slot_ += elapsed - elapsed % 40; // Skip missed slots, no catch-up samples.
      if (ms - window_ >= 1000) {
        samples = total_;
        activeSamples = active_;
        motionValid = samples >= 15;
        moving = motionValid && activeSamples * 5 >= samples;
        if (!motionValid) ++unknownWindows;
        else if (moving) ++movingWindows;
        else ++stillWindows;
        window_ += 1000;
        total_ = active_ = 0;
      }
    }
    uint8_t data[6];
    if (!readReg(wire, 0x35, data, 6)) { offline(ms); return; }
    float energy = 0;
    bool allZero = true, allFF = true;
    for (int i = 0; i < 3; ++i) {
      const int16_t raw = int16_t(data[2*i] | (uint16_t(data[2*i+1]) << 8));
      allZero = allZero && raw == 0;
      allFF = allFF && raw == -1;
      const float g = raw / 4096.0f;
      if (!seeded_) gravity_[i] = g;
      gravity_[i] += 0.12f * (g - gravity_[i]);
      const float delta = g - gravity_[i];
      energy += delta * delta;
    }
    if (allZero || allFF) { offline(ms); return; }
    lastSampleMs = ms;
    seeded_ = true;
    ++total_;
    if (energy > 0.10f * 0.10f) ++active_;
  }

 private:
  enum State { Probe, Increment, Disable, Range, Enable, Check, Run, Retry };
  State state_ = Probe;
  uint8_t addr_ = 0x6A;
  uint32_t changed_ = 0, slot_ = 0, window_ = 0;
  uint16_t total_ = 0, active_ = 0;
  float gravity_[3] = {};
  bool seeded_ = false;

  void invalidate() {
    moving = motionValid = seeded_ = false;
    samples = activeSamples = total_ = active_ = 0;
  }

  void offline(uint32_t ms) {
    ++errors;
    invalidate();
    addr_ = 0x6A;
    changed_ = ms;
    state_ = Retry;
  }

  template<class Bus>
  bool readReg(Bus &wire, uint8_t reg, uint8_t *out, uint8_t n) {
    wire.beginTransmission(addr_);
    wire.write(reg);
    if (wire.endTransmission(false) != 0 ||
        wire.requestFrom(addr_, n, uint8_t(true)) != n) return false;
    for (int i = 0; i < n; ++i) {
      const int v = wire.read();
      if (v < 0) return false;
      out[i] = uint8_t(v);
    }
    return true;
  }

  template<class Bus>
  bool writeReg(Bus &wire, uint8_t reg, uint8_t value) {
    wire.beginTransmission(addr_);
    wire.write(reg);
    wire.write(value);
    return wire.endTransmission() == 0;
  }
};

}  // namespace focuslink
