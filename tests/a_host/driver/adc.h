#pragma once
#include <cassert>
using esp_err_t = int;
constexpr int ESP_OK = 0, ADC2_CHANNEL_4 = 4, ADC_WIDTH_BIT_12 = 12, ADC_ATTEN_DB_12 = 3;
namespace bench {
  static int setupResult = 0, sample = 2048, readResult = 0;
  static uint32_t delayedTick = 0;
}
inline int adc2_config_channel_atten(int ch, int atten) {
  assert(ch == ADC2_CHANNEL_4 && atten == ADC_ATTEN_DB_12);
  return bench::setupResult;
}
inline int adc2_get_raw(int ch, int width, int *out) {
  assert(ch == ADC2_CHANNEL_4 && width == ADC_WIDTH_BIT_12);
  if (bench::now == bench::delayedTick) bench::now += 8;
  *out = bench::sample;
  return bench::readResult;
}
