#pragma once

#include <cinttypes>
#include <stdio.h>
#include "Ecg.h"
#include "Sensors.h"

namespace focuslink {

// Status describes the last snapshot, not a board identification or a diagnosis.
inline const char *ppgStatus(const SensorSnapshot &s, bool enabled) {
  if (!enabled) return "disabled";
  if (s.initFailures & PPG_INIT_FAILED) return "init_error";
  if (!s.ppgOnline) {
    if (s.ppgId && s.ppgId != 0x11 && s.ppgId != 0x15) return "id_mismatch";
    return s.ppgErrors || s.ppgSamples ? "offline" : "waiting";
  }
  if (!s.fingerPresent) return "no_contact";
  return s.pulseValid ? "ready" : "no_pulse";
}

inline const char *environmentStatus(const SensorSnapshot &s, bool enabled) {
  if (!enabled) return "disabled";
  if (s.initFailures & ENV_INIT_FAILED) return "init_error";
  if (!s.environmentOnline) {
    if (s.environmentId && s.environmentId != 0x15) return "id_mismatch";
    return s.environmentErrors || s.environmentSamples ? "offline" : "waiting";
  }
  return s.environmentValid ? "ready" : "no_baseline";
}

inline const char *motionStatus(const SensorSnapshot &s, bool enabled) {
  if (!enabled) return "disabled";
  if (!s.motionOnline)
    return s.motionErrors || s.motionMs || s.stillWindows || s.movingWindows ||
           s.unknownWindows ? "offline" : "waiting";
  if (s.motionValid) return "ready";
  return s.motionSamples ? "sparse" : "waiting";
}

inline const char *ecgStatus(const SensorSnapshot &s, bool enabled) {
  if (!enabled) return "disabled";
  if (s.initFailures & ECG_INIT_FAILED) return "init_error";
  if (!s.ecgSamples && !s.adcErrors) return "waiting";
  if (s.timestampMs - s.ecgMs > 40) return "stale";
  if (!s.adcOk) return "adc_error";
  if (s.leadsOff) return "leads_off";
  if (Ecg::clipped(s.ecg)) return "clipped";
  return s.ecgValid ? "ready" : "no_rr";
}

// A read-only diagnostic response. Only fixed labels, validity flags and counts.
// No task data, optical amplitudes, waveform, pulse rate or network credentials.
inline bool formatSensorStatus(char *out, size_t size, uint32_t boot,
                               const SensorOptions &enabled, const SensorSnapshot &s) {
  if (!out || !size) return false;
  const int n = snprintf(out, size,
      "{\"boot\":%" PRIu32 ",\"timestampMs\":%" PRIu32
      ",\"motion\":{\"status\":\"%s\",\"errors\":%" PRIu32
      ",\"samples\":%u,\"activeSamples\":%u,\"stillWindows\":%" PRIu32
      ",\"movingWindows\":%" PRIu32 ",\"unknownWindows\":%" PRIu32 "}"
      ",\"ppg\":{\"status\":\"%s\",\"id\":%u,\"samples\":%" PRIu32
      ",\"errors\":%" PRIu32 ",\"pulseValid\":%s,\"spo2Valid\":%s}"
      ",\"environment\":{\"status\":\"%s\",\"id\":%u,\"samples\":%" PRIu32
      ",\"errors\":%" PRIu32 "}"
      ",\"ecg\":{\"status\":\"%s\",\"samples\":%" PRIu32
      ",\"errors\":%" PRIu32 ",\"lastError\":%" PRId32
      ",\"missed\":%" PRIu32 ",\"maxIntervalMs\":%" PRIu32
      ",\"leadOffSamples\":%" PRIu32 ",\"clippedSamples\":%" PRIu32
      ",\"heartRateValid\":%s,\"hrvValid\":%s}}",
      boot, s.timestampMs, motionStatus(s, enabled.motion), s.motionErrors,
      unsigned(s.motionSamples), unsigned(s.activeSamples), s.stillWindows,
      s.movingWindows, s.unknownWindows,
      ppgStatus(s, enabled.ppg), unsigned(s.ppgId), s.ppgSamples, s.ppgErrors,
      s.pulseValid ? "true" : "false", s.spo2Valid ? "true" : "false",
      environmentStatus(s, enabled.environment), unsigned(s.environmentId),
      s.environmentSamples, s.environmentErrors,
      ecgStatus(s, enabled.ecg), s.ecgSamples, s.adcErrors, s.lastAdcError,
      s.missedSamples, s.maxIntervalMs, s.leadOffSamples, s.clippedSamples,
      s.heartRateValid ? "true" : "false", s.hrvValid ? "true" : "false");
  return n >= 0 && size_t(n) < size;
}

}  // namespace focuslink
