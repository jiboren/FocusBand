#include <Arduino.h>
#include <math.h>
#include "Sensors.h"

/*
 * Sensors.cpp —— 成员 A 负责的真实传感器实现
 * ----------------------------------------------------------------------------
 * 当前是 B 放的模拟实现，仅用于屏幕/触摸/学习逻辑联调。
 * 成员 A 替换本文件时请保留：
 *   - SensorData sensorData;  // 全局对象，定义在这里
 *   - void initSensors();
 *   - void updateSensors();   // 用 millis() 控制采样周期
 *   - 每次产生新的心电采样时 sensorData.sampleSeq++
 *
 * 真实接线（与 BoardConfig.h 一致）：
 *   AD8232 OUTPUT -> ADS1115 A0 -> TCA9548A 通道 2 -> Wire1 (GPIO15/16)
 *   MAX30102      -> TCA9548A 通道 1 -> Wire1
 *   MAX30105      -> TCA9548A 通道 0 -> Wire1
 *   AD8232 LO+/-  -> GPIO18 / GPIO21（可选，数字输入）
 *   QMI8658       -> 板载 Wire（GPIO6/7，与触摸共用，不要重新 Wire.begin）
 *   WiFi 启用时 ADC2 不可用，因此不要直接用 GPIO15~18 采 AD8232 模拟量。
 */

SensorData sensorData;

static uint32_t sLastEcgMs = 0;
static uint32_t sLastSlowMs = 0;
static float sBeatPhase = 0.0f;
static uint32_t sRng = 0x12345678UL;

static float mockGaussian(float x, float mu, float sigma)
{
    float d = (x - mu) / sigma;
    return expf(-0.5f * d * d);
}

static int mockNoise(void)
{
    sRng = sRng * 1664525UL + 1013904223UL;
    return (int)((sRng >> 16) % 21UL) - 10;
}

static int mockEcgSample(float phase)
{
    float v = 0.0f;
    v += 0.12f * mockGaussian(phase, 0.18f, 0.035f);   // P
    v += -0.16f * mockGaussian(phase, 0.285f, 0.010f); // Q
    v += 1.00f * mockGaussian(phase, 0.315f, 0.008f);  // R
    v += -0.25f * mockGaussian(phase, 0.345f, 0.012f); // S
    v += 0.22f * mockGaussian(phase, 0.530f, 0.055f);  // T

    int raw = (int)(2048.0f + v * 900.0f) + mockNoise();
    if (raw < 0) raw = 0;
    if (raw > 4095) raw = 4095;
    return raw;
}

static void mockUpdateSlow(uint32_t nowMs)
{
    float t = nowMs / 1000.0f;
    sensorData.heartRate = 72.0f + 5.0f * sinf(t * 0.15f) + 2.0f * sinf(t * 0.70f);
    sensorData.spo2 = 97.0f + 0.8f * sinf(t * 0.10f);
    sensorData.hrv = 42.0f + 8.0f * sinf(t * 0.09f) + 2.0f * sinf(t * 0.47f);
    sensorData.environment =
        (long)(1000.0f + 150.0f * sinf(t * 0.20f) + 80.0f * sinf(t * 0.70f));

    sensorData.moving = false;
    sensorData.motionValid = true;
    sensorData.ppgValid = true;
    sensorData.hrvValid = true;
    sensorData.environmentValid = true;
}

void initSensors()
{
    sensorData = SensorData();
    sensorData.sampleSeq = 0;
    sensorData.ecgValid = true;
    mockUpdateSlow(millis());

    sLastEcgMs = millis();
    sLastSlowMs = millis();
    sBeatPhase = 0.0f;
    sRng = 0x12345678UL;
}

void updateSensors()
{
    uint32_t now = millis();

    if (now - sLastSlowMs >= 100UL) {
        sLastSlowMs = now;
        mockUpdateSlow(now);
    }

    // 模拟 200 Hz 心电采样；真实实现可用 ADS1115 的数据率/定时器控制。
    if (now - sLastEcgMs < 5UL) return;
    sLastEcgMs = now;

    sensorData.ecg = mockEcgSample(sBeatPhase);
    sensorData.ecgValid = true;
    sensorData.sampleSeq++;

    sBeatPhase += (sensorData.heartRate / 60.0f) * 0.005f;
    while (sBeatPhase >= 1.0f) sBeatPhase -= 1.0f;
}
