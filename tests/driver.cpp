// Exercise the real tasks for a bounded number of ticks. No board or serial port.
#include "../FocusLink/Sensors.cpp"
#include "../FocusLink/SensorStatus.h"
#include <string>

static void run(bench::Worker fn, int ticks) {
  assert(fn && ticks > 0);
  bench::ticks = ticks;
  try { fn(nullptr); assert(false); } catch (const bench::Stop &) {}
  assert(!guard);
}

static void imuStill() {
  for (unsigned i = 0; i < 2150; ++i) {
    updateSensors();
    ++bench::now;
  }
  auto s = getSensorSnapshot();
  assert(s.motionOnline && s.motionValid && !s.moving && s.stillWindows == 2);
  assert(s.motionSamples == 25 && !s.movingWindows && !s.unknownWindows);
  assert(std::string(motionStatus(s, true)) == "ready");
  bench::now += 250;
  s = getSensorSnapshot();
  assert(!s.motionOnline && !s.motionValid && !s.motionSamples);
  Wire.connected = false;
  updateSensors();
  s = getSensorSnapshot();
  assert(s.motionErrors == 1 && s.stillWindows == 2);
}

int main(int argc, char **argv) {
  assert(argc == 2);
  const std::string mode = argv[1];
  SensorOptions opts;
  opts.motion = opts.ecg = opts.environment = true;
  opts.useLoMinus = true;
  assert(!initSensors(opts)); // Reject purple SCL + LO- before touching a bus.
  opts.useLoMinus = false;
  if (mode == "setup") {
    Wire1.begins = false;
    bench::setupResult = -21;
    assert(!initSensors(opts));
    assert(!bench::ecg && bench::optic);
    run(bench::optic, 8);
    const auto s = getSensorSnapshot();
    assert(s.initFailures == (PPG_INIT_FAILED | ECG_INIT_FAILED));
    assert(s.lastAdcError == -21 && s.adcErrors == 0);
    assert(!s.ppgErrors && s.environmentErrors == 1);
    assert(std::string(ppgStatus(s, true)) == "init_error");
    assert(std::string(ecgStatus(s, true)) == "init_error");
    assert(std::string(environmentStatus(s, true)) == "offline");
    imuStill();
  } else if (mode == "tasks") {
    bench::taskFailure = true;
    assert(!initSensors(opts));
    assert(!bench::ecg && !bench::optic);
    assert(getSensorSnapshot().initFailures == (PPG_INIT_FAILED | ENV_INIT_FAILED | ECG_INIT_FAILED));
    imuStill();
  } else if (mode == "bare") {
    opts.ppg = opts.ecg = opts.environment = false;
    assert(initSensors(opts));
    assert(!bench::ecg && !bench::optic && !getSensorSnapshot().initFailures);
    imuStill();
  } else {
    assert(mode == "runtime" && initSensors(opts));
    run(bench::optic, 10); // No external devices on either fake I2C bus.
    auto s = getSensorSnapshot();
    assert(!s.initFailures && s.ppgErrors == 1 && s.environmentErrors == 1);
    assert(!s.ppgOnline && !s.environmentOnline);
    bench::readResult = 263;
    run(bench::ecg, 1);
    s = getSensorSnapshot();
    assert(!s.adcOk && !s.ecgSamples && s.adcErrors == 1 && s.lastAdcError == 263);
    assert(std::string(ecgStatus(s, true)) == "adc_error");
    bench::readResult = 0;
    bench::off = true;
    bench::sample = 4095;
    run(bench::ecg, 1);
    assert(std::string(ecgStatus(getSensorSnapshot(), true)) == "leads_off");
    bench::off = false;
    run(bench::ecg, 1);
    assert(std::string(ecgStatus(getSensorSnapshot(), true)) == "clipped");
    bench::sample = 2048;
    bench::delayedTick = bench::now + 4;
    run(bench::ecg, 3);
    s = getSensorSnapshot();
    assert(s.ecgSamples == 5 && s.adcOk && s.leadOffSamples == 1 && s.clippedSamples == 1);
    assert(s.missedSamples == 2 && s.maxIntervalMs == 12 && s.lastAdcError == 263);
    assert(std::string(ecgStatus(s, true)) == "no_rr");
    EcgSample points[8];
    uint32_t cursor = 0;
    assert(readEcgSamples(cursor, points, 8) == 6);
    assert(!points[0].valid && !points[1].valid && !points[2].valid);
    assert(points[3].valid && points[3].gap && points[4].gap && !points[5].gap);
    bench::now += 41;
    s = getSensorSnapshot();
    assert(!s.adcOk && !s.ecg && std::string(ecgStatus(s, true)) == "stale");
    // A stalled sampling task must not leave old raw values on a new snapshot.
    shared.ppgOnline = shared.fingerPresent = shared.pulseValid = true;
    shared.environmentOnline = shared.environmentValid = true;
    shared.ppgSamples = shared.environmentSamples = 1;
    shared.ppgMs = shared.environmentMs = bench::now = UINT32_MAX - 27;
    shared.red = shared.ir = shared.environmentRaw = 30000;
    bench::now += 150;
    s = getSensorSnapshot();
    assert(!s.ppgOnline && !s.fingerPresent && !s.pulseValid && !s.red && !s.ir);
    assert(s.environmentOnline && s.environmentValid);
    bench::now += 150;
    s = getSensorSnapshot();
    assert(!s.environmentOnline && !s.environmentValid && !s.environmentRaw);
    imuStill();
  }
  assert(!initSensors(opts)); // No duplicate tasks on retry.
  std::printf("PASS driver: %s\n", argv[1]);
}
