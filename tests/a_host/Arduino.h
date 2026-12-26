#pragma once
// Only the host driver harness uses this include path.
#include <cassert>
#include <cstdint>
#include <cstring>

constexpr unsigned configTICK_RATE_HZ = 1000;
using TickType_t = uint32_t;
using portMUX_TYPE = bool;
constexpr bool portMUX_INITIALIZER_UNLOCKED = false;
inline void portENTER_CRITICAL(bool *lock) { assert(!*lock); *lock = true; }
inline void portEXIT_CRITICAL(bool *lock) { assert(*lock); *lock = false; }
constexpr int HIGH = 1, LOW = 0, INPUT_PULLUP = 2, OUTPUT_OPEN_DRAIN = 3;
constexpr int pdPASS = 1;
inline unsigned pdMS_TO_TICKS(unsigned ms) { return ms; }

namespace bench {
  using Worker = void (*)(void *);
  static Worker optic = nullptr, ecg = nullptr;
  static bool taskFailure = false, off = false;
  static uint32_t now = 100, microsNow = 0;
  static int ticks = 0;
  struct Stop {};
}
inline uint32_t millis() { return bench::now; }
inline uint32_t micros() { return bench::microsNow++; }
inline void delayMicroseconds(unsigned us) { bench::microsNow += us; }
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
inline int digitalRead(int pin) { return pin == 16 ? int(bench::off) : 1; }
inline TickType_t xTaskGetTickCount() { return millis(); }
inline int xTaskCreatePinnedToCore(bench::Worker fn, const char *name, int, void *,
                                   int, void *, int) {
  if (bench::taskFailure) return 0;
  if (!std::strcmp(name, "fl-optical")) bench::optic = fn;
  else { assert(!std::strcmp(name, "fl-ecg")); bench::ecg = fn; }
  return pdPASS;
}
inline void vTaskDelay(unsigned ms) {
  bench::now += ms;
  if (!--bench::ticks) throw bench::Stop{};
}
inline void vTaskDelayUntil(TickType_t *tick, unsigned ms) {
  *tick += ms;
  vTaskDelay(ms);
}
