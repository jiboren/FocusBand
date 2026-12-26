// Standalone bench sketch only. From the repo root: python tools/sensors.py sketch
// Never connect electrodes to a person during USB debugging. Use a simulator.
#include <Arduino.h>
#include <Wire.h>
#include "Sensors.h"
#include "SensorStatus.h"

// Start with the green module only. Change these only after checking wiring.
constexpr bool GREEN = true;
constexpr bool PURPLE = false;
constexpr bool ECG = false;
constexpr bool LO_MINUS = false;  // GPIO33 shared with purple SCL
constexpr bool MOTION = false;
constexpr bool PLOT_ECG = false;  // Arduino Serial Plotter instead of status log
static_assert(!LO_MINUS || (ECG && !PURPLE), "GPIO33 conflict or ECG disabled");
static_assert(!PLOT_ECG || ECG, "Enable ECG first");

void setup() {
  Serial.begin(115200);
  if (MOTION) {
    Wire.begin(6, 7, 400000);
    Wire.setTimeOut(10);
  }
  SensorOptions options;
  options.ppg = GREEN;
  options.environment = PURPLE;
  options.ecg = ECG;
  options.useLoMinus = LO_MINUS;
  options.motion = MOTION;
  if (!initSensors(options)) Serial.println("Partial startup failure. Check the status of each module.");
}

void loop() {
  updateSensors();
  if (PLOT_ECG) {
    static uint32_t cursor = 0;
    EcgSample points[16];
    const size_t n = readEcgSamples(cursor, points, 16);
    for (size_t i = 0; i < n; ++i) {
      const EcgSample &p = points[i];
      Serial.printf("ECG:%d,Gap:%d\n", p.valid ? int(p.filtered) : 0, p.gap ? 100 : 0);
    }
  } else {
    static uint32_t last = 0;
    const SensorSnapshot s = getSensorSnapshot();
    if (s.timestampMs - last >= 1000) {
      last = s.timestampMs;
      Serial.printf("ms=%lu", (unsigned long)last);
      if (GREEN) {
        Serial.printf(" status=%s", focuslink::ppgStatus(s, true));
        Serial.printf(" GREEN id=0x%02X online=%d n=%lu err=%lu red=%lu ir=%lu finger=%d",
                      s.ppgId, s.ppgOnline, (unsigned long)s.ppgSamples,
                      (unsigned long)s.ppgErrors, (unsigned long)s.red, (unsigned long)s.ir,
                      s.fingerPresent);
        if (s.pulseValid) Serial.printf(" pulse=%.1f", s.pulseRate);
        else Serial.print(" pulse=--");
        if (s.spo2Valid) Serial.printf(" SpO2_est=%.1f%%", s.spo2);
        else Serial.print(" SpO2_est=--");
      }
      if (PURPLE) {
        Serial.printf(" status=%s", focuslink::environmentStatus(s, true));
        Serial.printf(" PURPLE id=0x%02X online=%d n=%lu err=%lu raw=%lu",
                      s.environmentId, s.environmentOnline, (unsigned long)s.environmentSamples,
                      (unsigned long)s.environmentErrors, (unsigned long)s.environmentRaw);
        if (s.environmentValid)
          Serial.printf(" delta=%.1f%% alert=%d", s.environment, s.environmentAlert);
        else Serial.print(" delta=--");
      }
      if (ECG) {
        Serial.printf(" status=%s", focuslink::ecgStatus(s, true));
        Serial.printf(" ECG ok=%d n=%lu err=%lu missed=%lu maxDt=%lu off=%d",
                      s.adcOk, (unsigned long)s.ecgSamples, (unsigned long)s.adcErrors,
                      (unsigned long)s.missedSamples, (unsigned long)s.maxIntervalMs, s.leadsOff);
        Serial.printf(" lastErr=%ld leads=%lu clipped=%lu", (long)s.lastAdcError,
                      (unsigned long)s.leadOffSamples, (unsigned long)s.clippedSamples);
        if (s.adcOk) Serial.printf(" raw=%u", unsigned(s.ecg));
        if (s.ecgValid) Serial.printf(" RR=%u", unsigned(s.rrMs));
        if (s.heartRateValid) Serial.printf(" bpm=%.1f", s.heartRate);
        else Serial.print(" bpm=--");
        if (s.hrvValid) Serial.printf(" RMSSD=%.1f", s.hrv);
        else Serial.print(" RMSSD=--");
      }
      if (MOTION)
        Serial.printf(" status=%s motion=%s active=%u/%u", focuslink::motionStatus(s, true),
                      !s.motionValid ? "?" : (s.moving ? "1" : "0"),
                      unsigned(s.activeSamples), unsigned(s.motionSamples));
      Serial.println();
    }
  }
  delay(1);
}
