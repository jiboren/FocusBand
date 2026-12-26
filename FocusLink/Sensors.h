#pragma once

#include <stddef.h>
#include <stdint.h>

// A owns this snapshot. B and C can include this header directly. No Wi-Fi,
// TFT, JSON or Arduino types leak into the interface.
struct SensorOptions {
  bool ppg = true;           // Green board on Wire1, GPIO17/18
  bool environment = false; // Purple board, separate bus on GPIO21/33
  bool ecg = false;          // AD8232 OUTPUT -> GPIO15, LO+ -> GPIO16
  bool motion = false;       // B must start Wire on GPIO6/7 first
  bool useLoMinus = false;   // Optional LO- on GPIO33 ONLY without purple board
};

// Per-driver startup errors. Runtime disconnects are reported separately.
enum SensorInitFailure : uint8_t {
  PPG_INIT_FAILED = 1, ENV_INIT_FAILED = 2, ECG_INIT_FAILED = 4
};

struct SensorSnapshot {
  uint32_t timestampMs = 0;  // millis() at snapshot time
  bool ecgValid = false, heartRateValid = false, hrvValid = false;
  bool leadsOff = false, adcOk = false;
  uint16_t ecg = 0, rrMs = 0;
  int16_t ecgFiltered = 0;
  float heartRate = 0, hrv = 0;  // ECG only, bpm and ms
  uint32_t ecgMs = 0, ecgSamples = 0, adcErrors = 0, missedSamples = 0;
  uint32_t maxIntervalMs = 0;

  uint8_t ppgId = 0, environmentId = 0;
  bool ppgOnline = false, fingerPresent = false, ppgValid = false;
  bool pulseValid = false, spo2Valid = false;
  float pulseRate = 0, spo2 = 0;  // Optical, bpm and estimated %
  uint32_t red = 0, ir = 0, ppgMs = 0, ppgSamples = 0, ppgErrors = 0;

  bool environmentOnline = false, environmentValid = false, environmentAlert = false;
  float environment = 0;  // optical change from baseline in %, NOT ug/m3
  uint32_t environmentRaw = 0, environmentMs = 0;
  uint32_t environmentSamples = 0, environmentErrors = 0;

  bool moving = false, motionValid = false;
  uint16_t motionSamples = 0, activeSamples = 0;

  // Diagnostics are copied under the same lock as the values above.
  uint8_t initFailures = 0;
  int32_t lastAdcError = 0;  // Last non-zero ESP error, retained after recovery
  uint32_t leadOffSamples = 0, clippedSamples = 0; // Disjoint subsets of ecgSamples
  bool motionOnline = false;
  uint32_t motionMs = 0, motionErrors = 0;
  uint32_t stillWindows = 0, movingWindows = 0, unknownWindows = 0;
};

struct EcgSample {
  uint32_t sequence, timestampMs;
  uint16_t raw;
  int16_t filtered;
  bool valid;  // ADC read succeeded, selected lead(s) on, no clipping
  bool gap;    // break the plot BEFORE this point
};

// Call ONE init variant once in setup. The no-argument default probes green only.
// On partial failure the other modules keep running. Inspect initFailures.
void initSensors();
bool initSensors(const SensorOptions &options);
void updateSensors();  // call in loop, including when the page is disconnected
SensorSnapshot getSensorSnapshot();

// Independent cursor per reader. Initialize to 0. Returns the number copied,
// advances cursor, marks the first point after a lost window with gap=true.
size_t readEcgSamples(uint32_t &cursor, EcgSample *out, size_t capacity);
