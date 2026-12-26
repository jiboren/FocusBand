#include "Sensors.h"
#include "Ecg.h"
#include "EcgHistory.h"
#include "MaxFifo.h"
#include "Motion.h"
#include "MaxBus.h"
#include <driver/adc.h>
#include <esp_idf_version.h>
#include <soc/adc_channel.h>

namespace {
using namespace focuslink;
SensorOptions config;
SensorSnapshot shared;
EcgHistory<512> history;
Motion motion;
uint32_t lastMotionUpdate = 0;
bool initialized = false;
portMUX_TYPE guard = portMUX_INITIALIZER_UNLOCKED;
constexpr int kLoPlus = 16, kLoMinus = 33;
constexpr uint32_t kPeriodMs = 4;
static_assert(configTICK_RATE_HZ == 1000, "This ESP32-S3 build requires a 1 ms RTOS tick");
static_assert(ADC2_CHANNEL_4_GPIO_NUM == 15, "Recheck ADC2 pin for this target");

void ecgWorker(void *) {
  Ecg filter;
  TickType_t wake = xTaskGetTickCount();
  bool started = false, previousValid = false;
  uint32_t previous = 0;
  for (;;) {
    // Never synthesize missing points or let an ADC2 failure appear as zero bpm.
    const bool off = digitalRead(kLoPlus) || (config.useLoMinus && digitalRead(kLoMinus));
    int raw = 0;
    const bool ok = adc2_get_raw(ADC2_CHANNEL_4, ADC_WIDTH_BIT_12, &raw) == ESP_OK;
    const uint32_t now = millis();
    const uint32_t dt = started ? now - previous : 0;
    const bool gap = started && (dt >= 2 * kPeriodMs || !dt);
    if (gap) filter.reset();
    const uint16_t value = ok ? uint16_t(raw) : 0;
    filter.sample(now, value, off || !ok);
    const bool valid = ok && !off && value > 32 && value < 4063;
    EcgSample point = {0, now, value, filter.filtered, valid,
                       !previousValid || gap || !valid};
    portENTER_CRITICAL(&guard);
    if (dt > shared.maxIntervalMs) shared.maxIntervalMs = dt;
    if (dt >= 2 * kPeriodMs) shared.missedSamples += dt / kPeriodMs - 1;
    if (ok) ++shared.ecgSamples;
    else ++shared.adcErrors;
    shared.adcOk = ok;
    shared.leadsOff = off;
    shared.ecgMs = now;
    shared.ecg = value;
    shared.ecgFiltered = filter.filtered;
    shared.ecgValid = filter.ecgValid;
    shared.rrMs = filter.rrMs;
    shared.heartRate = filter.heartRate;
    shared.heartRateValid = filter.heartRateValid;
    shared.hrv = filter.hrv;
    shared.hrvValid = filter.hrvValid;
    history.append(point);
    portEXIT_CRITICAL(&guard);
    previous = now;
    previousValid = valid;
    started = true;
    const TickType_t tick = xTaskGetTickCount();
    if (tick - wake >= kPeriodMs) wake = tick;
    vTaskDelayUntil(&wake, kPeriodMs);
  }
}

void opticalWorker(void *) {
  static MaxFifo green(false), purple(true);
  GreenBus greenBus;
  PurpleBus purpleBus;
  if (config.environment) purpleBus.begin();
  for (;;) {
    if (config.ppg) green.update(millis(), greenBus);
    if (config.environment) purple.update(millis(), purpleBus);
    portENTER_CRITICAL(&guard);
    shared.ppgOnline = green.online;
    shared.ppgId = green.partId;
    shared.ppgErrors = green.errors;
    shared.ppgSamples = green.samples;
    shared.ppgMs = green.lastSampleMs;
    shared.red = green.red;
    shared.ir = green.ir;
    shared.fingerPresent = green.ppg.fingerPresent;
    shared.ppgValid = green.ppg.ppgValid;
    shared.pulseValid = green.ppg.pulseValid;
    shared.pulseRate = green.ppg.pulseRate;
    shared.spo2Valid = green.ppg.spo2Valid;
    shared.spo2 = green.ppg.spo2;
    shared.environmentOnline = purple.online;
    shared.environmentId = purple.partId;
    shared.environmentErrors = purple.errors;
    shared.environmentSamples = purple.samples;
    shared.environmentMs = purple.lastSampleMs;
    shared.environmentRaw = purple.red;
    shared.environmentValid = purple.env.environmentValid;
    shared.environment = purple.env.environment;
    shared.environmentAlert = purple.env.environmentAlert;
    portEXIT_CRITICAL(&guard);
    vTaskDelay(pdMS_TO_TICKS(2));
  }
}
}  // namespace

void initSensors() { (void)initSensors(SensorOptions{}); }

bool initSensors(const SensorOptions &options) {
  if (initialized || (options.useLoMinus && (!options.ecg || options.environment)))
    return false;
  config = options;
  if (config.ecg) {
    pinMode(kLoPlus, INPUT_PULLUP);
    if (config.useLoMinus) pinMode(kLoMinus, INPUT_PULLUP);
    // ESP-IDF 4.4.7 renamed the same ADC attenuation setting (enum value 3).
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(4, 4, 7)
    constexpr auto atten = ADC_ATTEN_DB_12;
#else
    constexpr auto atten = ADC_ATTEN_DB_11;
#endif
    if (adc2_config_channel_atten(ADC2_CHANNEL_4, atten) != ESP_OK)
      return false;
  }
  if (config.ppg && !focuslink::GreenBus().begin()) return false;
  // On allocation failure, leave the disabled subsystem invalid. Report the
  // failure to setup; never start a second copy of a worker.
  initialized = true;
  bool ok = true;
  if (config.ppg || config.environment)
    ok = xTaskCreatePinnedToCore(opticalWorker, "fl-optical", 6144, nullptr,
                                 2, nullptr, 1) == pdPASS;
  if (config.ecg && xTaskCreatePinnedToCore(ecgWorker, "fl-ecg", 4096, nullptr,
                                           4, nullptr, 1) != pdPASS) ok = false;
  return ok;
}

void updateSensors() {
  // Only the main loop touches the shared screen/IMU bus.
  if (!initialized || !config.motion) return;
  const uint32_t now = millis();
  motion.update(now, Wire);
  portENTER_CRITICAL(&guard);
  shared.motionValid = motion.motionValid;
  shared.moving = motion.moving;
  shared.motionSamples = motion.samples;
  shared.activeSamples = motion.activeSamples;
  lastMotionUpdate = now;
  portEXIT_CRITICAL(&guard);
}

SensorSnapshot getSensorSnapshot() {
  portENTER_CRITICAL(&guard);
  SensorSnapshot s = shared;
  const uint32_t motionMs = lastMotionUpdate;
  portEXIT_CRITICAL(&guard);
  s.timestampMs = millis();
  if (s.timestampMs - s.ecgMs > 40) {
    s.adcOk = s.ecgValid = s.heartRateValid = s.hrvValid = false;
    s.heartRate = s.hrv = 0;
    s.rrMs = 0;
  }
  if (s.timestampMs - s.ppgMs >= 150) {
    s.ppgOnline = s.fingerPresent = s.ppgValid = s.pulseValid = s.spo2Valid = false;
    s.pulseRate = s.spo2 = 0;
  }
  if (s.timestampMs - s.environmentMs >= 300) {
    s.environmentOnline = s.environmentValid = s.environmentAlert = false;
    s.environment = 0;
  }
  if (s.timestampMs - motionMs >= 250) s.moving = s.motionValid = false;
  return s;
}

size_t readEcgSamples(uint32_t &cursor, EcgSample *out, size_t capacity) {
  // Limit lock time even if a caller supplies a very large buffer.
  portENTER_CRITICAL(&guard);
  const size_t n = history.read(cursor, out, capacity > 64 ? 64 : capacity);
  portEXIT_CRITICAL(&guard);
  return n;
}
