#pragma once

#include <stdint.h>
#include "Optical.h"

namespace focuslink {

// One instance per isolated 0x57 bus. Bus::read and ::write return true only
// for complete transfers. Call update in the acquisition task every 2-5 ms.
// ADI MAX30100 pp. 10-17, MAX30102 pp. 10-20, MAX30105 pp. 11-21.
class MaxFifo {
 public:
  explicit MaxFifo(bool isPurple) : purple(isPurple) {}

  Ppg ppg;
  Environment env;
  uint8_t partId = 0;
  bool online = false;
  uint32_t red = 0, ir = 0;
  uint32_t errors = 0, samples = 0, lastSampleMs = 0;

  template<class Bus>
  void update(uint32_t ms, Bus &bus) {
    if (ms - mark < waitMs) return;
    mark = ms;
    waitMs = 0;
    switch (state) {
      case Probe:
        // IDs 0x15 on both boards: the physical bus sets the role.
        partId = 0;
        if (!bus.read(0xFF, &partId, 1) ||
            (partId != 0x15 && (purple || partId != 0x11)) ||
            !bus.write(modeReg(), 0x40)) {
          fault();
          return;
        }
        state = Resetting;
        waitMs = 5;
        since = ms;
        return;
      case Resetting: {
        uint8_t mode = 0;
        if (ms - since > 100 || !bus.read(modeReg(), &mode, 1)) {
          fault();
        } else if ((mode & 0x40) != 0) {
          waitMs = 5;
        } else {
          step = 0;
          state = Configuring;
        }
        return;
      }
      case Configuring:
        if (!configureOne(bus)) fault();
        return;
      case Verifying: {
        uint8_t mode = 0;
        if (!bus.read(modeReg(), &mode, 1) || (mode & 0xC7) != modeValue()) {
          fault();
          return;
        }
        online = true;
        state = Running;
        since = ms;
        clockStarted = false;
        waitMs = period() * 2;
        return;
      }
      case Running:
        // For the small legacy FIFO even 160 ms without service can mean a
        // full wrap. Never bridge a sensor stall with synthetic sample times.
        if (ms - since >= (purple ? 300u : 150u) || !drain(ms, bus))
          fault();
        return;
    }
  }

 private:
  enum State { Probe, Resetting, Configuring, Verifying, Running };
  State state = Probe;
  bool purple, clockStarted = false;
  uint32_t mark = 0, since = 0, nextSampleMs = 0;
  uint16_t waitMs = 0;
  uint8_t step = 0;

  bool legacy() const { return partId == 0x11; }
  uint8_t modeReg() const { return legacy() ? 0x06 : 0x09; }
  uint8_t modeValue() const { return purple ? 0x02 : 0x03; }
  uint8_t period() const { return purple ? 20 : 10; }

  void fault() {
    ++errors;
    online = false;
    red = ir = 0;
    ppg.reset();
    env.reset();
    // Preserve partId for diagnostics and lastSampleMs for age reporting.
    state = Probe;
    waitMs = 750;
  }

  template<class Bus>
  bool configureOne(Bus &bus) {
    // Clear write, overflow and read pointers before enabling conversions.
    if (step < 3) return bus.write((legacy() ? 0x02 : 0x04) + step++, 0);
    if (legacy()) {
      switch (step++) {
        case 3: return bus.write(0x07, 0x47); // high res, 100 Hz, 16 bits
        case 4: return bus.write(0x09, 0x33); // red and IR about 11 mA
      }
    } else {
      switch (step++) {
        case 3: return bus.write(0x08, 0);    // no averaging or rollover
        case 4: return bus.write(0x0A, purple ? 0x23 : 0x27); // 50/100 Hz, 18 bits
        case 5: return bus.write(0x0C, purple ? 0x0F : 0x3F);
        case 6: return bus.write(0x0D, purple ? 0 : 0x3F);
      }
    }
    state = Verifying;
    return bus.write(modeReg(), modeValue());
  }

  static uint32_t read18(const uint8_t *p) {
    return (uint32_t(p[0] & 3) << 16) | (uint32_t(p[1]) << 8) | p[2];
  }

  template<class Bus>
  bool drain(uint32_t ms, Bus &bus) {
    const uint8_t pointers = legacy() ? 0x02 : 0x04;
    const uint8_t mask = legacy() ? 15 : 31;
    const uint8_t width = legacy() ? 4 : (purple ? 3 : 6);
    uint8_t status[3] = {};
    if (!bus.read(pointers, status, 3)) return false;
    // Read OVF_COUNTER before popping anything: a FIFO read clears it.
    if (status[0] > mask || status[1] != 0 || status[2] > mask) return false;
    const uint8_t queued = (status[0] + mask + 1 - status[2]) & mask;
    if (!queued) {
      waitMs = period();
      return true;
    }
    // Leave headroom for a conversion during a read on a slower software bus.
    if (queued >= mask) return false;
    uint8_t buffer[24] = {};
    const uint8_t limit = sizeof(buffer) / width;
    const uint8_t take = queued < limit ? queued : limit;
    if (!bus.read(pointers + 3, buffer, take * width)) return false;

    if (!clockStarted) {
      nextSampleMs = ms - (queued - 1u) * period();
      clockStarted = true;
    }
    for (uint8_t i = 0; i < take; ++i) {
      const uint8_t *p = buffer + i * width;
      if (legacy()) {
        ir = (uint32_t(p[0]) << 8) | p[1];  // MAX30100 IR first
        red = (uint32_t(p[2]) << 8) | p[3];
      } else {
        red = read18(p);
        ir = purple ? 0 : read18(p + 3);
      }
      if (purple) env.sample(nextSampleMs, red);
      else ppg.sample(nextSampleMs, red, ir, legacy());
      nextSampleMs += period();
      ++samples;
    }
    lastSampleMs = since = ms;
    waitMs = take < queued ? 0 : period() * 2;
    return true;
  }
};

}  // namespace focuslink
