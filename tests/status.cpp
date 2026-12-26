#include "../FocusLink/SensorStatus.h"
#include <cassert>
#include <cstring>
#include <string>

using namespace focuslink;
static void is(const char *actual, const char *expected) {
  assert(!std::strcmp(actual, expected));
}

int main() {
  SensorSnapshot s;
  is(motionStatus(s, false), "disabled");
  is(ppgStatus(s, false), "disabled");
  is(environmentStatus(s, false), "disabled");
  is(ecgStatus(s, false), "disabled");
  is(motionStatus(s, true), "waiting");
  is(ecgStatus(s, true), "waiting");
  is(ppgStatus(s, true), "waiting");
  is(environmentStatus(s, true), "waiting");
  s.initFailures = PPG_INIT_FAILED | ENV_INIT_FAILED | ECG_INIT_FAILED;
  is(environmentStatus(s, true), "init_error");
  is(ppgStatus(s, true), "init_error");
  is(ecgStatus(s, true), "init_error");
  s.initFailures = 0;
  s.ppgErrors = s.environmentErrors = s.motionErrors = 1;
  is(ppgStatus(s, true), "offline");
  is(environmentStatus(s, true), "offline");
  is(motionStatus(s, true), "offline");
  s.ppgId = 0x23;
  s.environmentId = 0x11;
  is(ppgStatus(s, true), "id_mismatch");
  is(environmentStatus(s, true), "id_mismatch");
  s.ppgId = 0x11;
  s.environmentId = 0x15;
  s.ppgOnline = s.environmentOnline = s.motionOnline = true;
  s.motionSamples = 3;
  is(motionStatus(s, true), "sparse");
  is(ppgStatus(s, true), "no_contact");
  is(environmentStatus(s, true), "no_baseline");
  s.fingerPresent = true;
  is(ppgStatus(s, true), "no_pulse");
  s.pulseValid = true;
  is(ppgStatus(s, true), "ready");
  assert(!s.spo2Valid);
  s.environmentValid = true;
  is(environmentStatus(s, true), "ready");
  s.adcOk = s.ecgValid = true;
  s.ecg = 2048;
  s.ecgSamples = 12;
  is(ecgStatus(s, true), "ready");
  assert(!s.heartRateValid && !s.hrvValid);
  SensorOptions opt;
  opt.environment = opt.motion = opt.ecg = true;
  // Longest labels and full-width counters fit in the HTTP handler's buffer.
  s.timestampMs = s.motionErrors = s.stillWindows = s.movingWindows = UINT32_MAX;
  s.unknownWindows = s.environmentSamples = s.environmentErrors = UINT32_MAX;
  s.ppgSamples = s.ppgErrors = s.ecgSamples = s.adcErrors = UINT32_MAX;
  s.maxIntervalMs = s.missedSamples = s.leadOffSamples = s.clippedSamples = UINT32_MAX;
  s.lastAdcError = INT32_MIN;
  s.activeSamples = s.motionSamples = UINT16_MAX;
  s.ppgOnline = s.environmentOnline = s.motionOnline = false;
  s.ppgId = s.environmentId = 255;
  s.initFailures = ECG_INIT_FAILED;
  char buf[768];
  assert(!formatSensorStatus(buf, 16, 0, opt, s));
  assert(!formatSensorStatus(nullptr, 0, 0, opt, s));
  assert(formatSensorStatus(buf, sizeof(buf), UINT32_MAX, opt, s));
  assert(std::strstr(buf, "\"lastError\":-2147483648") && std::strstr(buf, "4294967295"));
  std::printf("PASS diagnostics: bounded payload %u / 768 bytes\n", unsigned(std::strlen(buf)));
}
