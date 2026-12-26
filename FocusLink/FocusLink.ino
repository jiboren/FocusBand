// A direct wiring + B display/touch + C web and timer. No simulated sensors.
#include <Arduino.h>

#include "DataTypes.h"
#include "BoardConfig.h"
#include "Sensors.h"
#include "DisplayUI.h"
#include "Communication.h"
#include "StudyManager.h"

void setup()
{
    Serial.begin(115200);
    delay(150);
    Serial.println();
    Serial.println("FocusLink wristband booting...");

#if FOCUSLINK_ENABLE_WIFI
    initCommunication();  // B's core 2.0.17 observation: initialize Wi-Fi before UI task.
#else
    studyBegin();
    Serial.println("[test] Wi-Fi disabled");
#endif
    initDisplay();        // B: initialize touch/Wire before A starts the IMU.
    SensorOptions sensors;
    sensors.ppg = FOCUSLINK_ENABLE_PPG;
    sensors.motion = FOCUSLINK_ENABLE_IMU;
    sensors.ecg = FOCUSLINK_ENABLE_ECG;
    sensors.environment = FOCUSLINK_ENABLE_ENV;
    if (!initSensors(sensors)) Serial.println("[A] sensor startup failed or incomplete");
    Serial.printf("[A] enabled PPG=%d IMU=%d ECG=%d ENV=%d (check /state for signal)\n",
                  sensors.ppg, sensors.motion, sensors.ecg, sensors.environment);


    Serial.println("FocusLink wristband ready.");
#if FOCUSLINK_DEMO_MODE
    Serial.println("SHORT TIMER ONLY: focus=20s rest=10s");
#endif
}

void loop()
{
    updateSensors();
    handleTouch();
    updateStudyState();
#if FOCUSLINK_ENABLE_WIFI
    updateCommunication();
#endif
#if FOCUSLINK_ENABLE_ECG
    static uint32_t lastStats = 0;
    const uint32_t now = millis();
    if (now - lastStats >= 1000) {
        lastStats = now;
        const SensorSnapshot d = getSensorSnapshot();
        Serial.printf("[ECG] t=%lu wifi=%d samples=%lu errors=%lu missed=%lu maxDt=%lu adc=%d loPlus=%d lastErr=%ld leads=%lu clipped=%lu\n",
            (unsigned long)d.timestampMs, FOCUSLINK_ENABLE_WIFI,
            (unsigned long)d.ecgSamples, (unsigned long)d.adcErrors,
            (unsigned long)d.missedSamples, (unsigned long)d.maxIntervalMs,
            d.adcOk, d.leadsOff, (long)d.lastAdcError,
            (unsigned long)d.leadOffSamples, (unsigned long)d.clippedSamples);
    }
#endif
    updateDisplay();

    delay(1); // 让出 CPU 给 WiFi/系统任务；不要改成长时间 delay
}
