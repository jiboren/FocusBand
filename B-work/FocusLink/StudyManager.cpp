#include <Arduino.h>
#include <string.h>
#include "StudyManager.h"

/*
 * StudyManager.cpp —— 成员 C 负责学习计时/状态机
 * ----------------------------------------------------------------------------
 * 这是 C 模块的最小可运行实现：时间驱动 + 忽略次数 + 稍后提醒。
 * 成员 C 后续可在 studyUpdate() 中加入：
 *   - HRV 趋势明显变化 -> 辅助黄色提醒
 *   - 心率持续超出用户范围 -> 提示复测
 *   - 久坐且低活动 -> 建议起身
 *   - 传感器无效 -> 暂停相关判断
 * 但必须保留 StudyState 字段与公开函数名。
 */

#if FOCUSLINK_DEMO_MODE
  #define STUDY_DEFAULT_FOCUS_SEC   (20UL)   // 演示：20 秒
  #define STUDY_DEFAULT_REST_SEC    (10UL)   // 演示：10 秒
  #define STUDY_DEFAULT_TOTAL_SEC   (60UL)   // 演示：60 秒
  #define STUDY_DEFAULT_SNOOZE_SEC  (8UL)    // 演示：8 秒
  #define STUDY_DEFAULT_SEDENTARY_SEC (30UL) // 演示：30 秒低活动即提醒
#else
  #define STUDY_DEFAULT_FOCUS_SEC   (45UL * 60UL)
  #define STUDY_DEFAULT_REST_SEC    (10UL * 60UL)
  #define STUDY_DEFAULT_TOTAL_SEC   (120UL * 60UL)
  #define STUDY_DEFAULT_SNOOZE_SEC  (5UL * 60UL)
  #define STUDY_DEFAULT_SEDENTARY_SEC (20UL * 60UL)
#endif

#define STUDY_DEFAULT_HR_MAX         120U
#define STUDY_DEFAULT_HRV_LOW         30U
#define STUDY_ALERT_HOLD_MS        10000UL   // HRV/心率需持续 10 秒才报警

StudyState studyState;

static bool sStudyInited = false;
static uint32_t sStudyLastMs = 0;
static uint32_t sFocusMsAccum = 0;
static uint32_t sRestMsAccum = 0;
static uint32_t sSnoozeEndMs = 0;
static uint32_t sHrvLowMs = 0;
static uint32_t sHrHighMs = 0;
static uint32_t sSedentaryMs = 0;

static void studyClearAlerts()
{
    studyState.alertMask = 0;
    sHrvLowMs = 0;
    sHrHighMs = 0;
    sSedentaryMs = 0;
}

static void studyStartRest();
static void studyEndRest();

static void studyEnsureInit()
{
    if (!sStudyInited) studyBegin();
}

void studyBegin()
{
    memset(&studyState, 0, sizeof(studyState));
    studyState.phase = STUDY_IDLE;
    studyState.running = false;
    studyState.focusTargetSec = STUDY_DEFAULT_FOCUS_SEC;
    studyState.restTargetSec = STUDY_DEFAULT_REST_SEC;
    studyState.totalTargetSec = STUDY_DEFAULT_TOTAL_SEC;
    studyState.level = LEVEL_GREEN;
    studyState.hrMaxBpm = STUDY_DEFAULT_HR_MAX;
    studyState.hrvLowMs = STUDY_DEFAULT_HRV_LOW;
    studyState.sedentarySec = STUDY_DEFAULT_SEDENTARY_SEC;
    studyClearAlerts();
    strncpy(studyState.taskName, "Math Review", sizeof(studyState.taskName) - 1);

    sStudyLastMs = millis();
    sFocusMsAccum = 0;
    sRestMsAccum = 0;
    sSnoozeEndMs = 0;
    sStudyInited = true;
}

void studyReset()
{
    studyBegin();
}

void studySetTargets(uint32_t focusSec, uint32_t restSec, uint32_t totalSec)
{
    studyEnsureInit();
    if (focusSec < 5) focusSec = 5;
    if (restSec < 4) restSec = 4;
    if (totalSec < focusSec) totalSec = focusSec;
    studyState.focusTargetSec = focusSec;
    studyState.restTargetSec = restSec;
    studyState.totalTargetSec = totalSec;
}

void studySetTaskName(const char* name)
{
    studyEnsureInit();
    if (!name) return;
    strncpy(studyState.taskName, name, sizeof(studyState.taskName) - 1);
    studyState.taskName[sizeof(studyState.taskName) - 1] = '\0';
}

void studySetThresholds(uint16_t hrMaxBpm, uint16_t hrvLowMs, uint32_t sedentarySec)
{
    studyEnsureInit();
    if (hrMaxBpm < 80) hrMaxBpm = 80;
    if (hrMaxBpm > 200) hrMaxBpm = 200;
    if (hrvLowMs < 10) hrvLowMs = 10;
    if (hrvLowMs > 100) hrvLowMs = 100;
    if (sedentarySec < 10) sedentarySec = 10;
    if (sedentarySec > 7200UL) sedentarySec = 7200UL;
    studyState.hrMaxBpm = hrMaxBpm;
    studyState.hrvLowMs = hrvLowMs;
    studyState.sedentarySec = sedentarySec;
}

static void studyEndRest()
{
    studyState.phase = STUDY_FOCUS;
    studyState.running = true;
    studyState.restRemainingSec = 0;
    studyState.currentFocusSec = 0;
    studyState.level = LEVEL_GREEN;
    studyClearAlerts();
    sRestMsAccum = 0;
    sFocusMsAccum = 0;
}

static void studyStartRest()
{
    if (studyState.phase == STUDY_FOCUS) {
        if (studyState.currentFocusSec > studyState.longestFocusSec)
            studyState.longestFocusSec = studyState.currentFocusSec;
    }
    studyState.phase = STUDY_REST;
    studyState.running = false;
    studyState.currentFocusSec = 0;
    studyState.restRemainingSec = studyState.restTargetSec;
    studyState.level = LEVEL_GREEN;
    studyState.snoozeRemainingSec = 0;
    studyClearAlerts();
    sSnoozeEndMs = 0;
    sRestMsAccum = 0;
    sFocusMsAccum = 0;
}

void studyToggleRest()
{
    studyEnsureInit();
    if (studyState.phase == STUDY_REST) {
        studyEndRest();
    } else {
        studyStartRest();
    }
}

// 单击：开始/暂停；休息中则结束休息并继续专注。
void studyPrimaryAction()
{
    studyEnsureInit();
    if (studyState.phase == STUDY_REST) {
        studyEndRest();
        return;
    }
    if (studyState.phase == STUDY_IDLE) {
        // 从 IDLE 重新开始视为新一次学习；上一轮统计应在结束学习后由 PC 保存。
        studyState.studyElapsedSec = 0;
        studyState.currentFocusSec = 0;
        studyState.longestFocusSec = 0;
        studyState.ignoredCount = 0;
        studyState.completedRests = 0;
        studyState.snoozeRemainingSec = 0;
        sSnoozeEndMs = 0;
        sFocusMsAccum = 0;
        sRestMsAccum = 0;
        studyClearAlerts();

        studyState.phase = STUDY_FOCUS;
        studyState.running = true;
        studyState.level = LEVEL_GREEN;
        sStudyLastMs = millis();
        return;
    }
    if (studyState.phase == STUDY_FOCUS) {
        studyState.running = !studyState.running;
    }
}

// 长按：仅在黄/红提醒时有效；记录忽略次数，暂时静音一段时间。
void studySnooze()
{
    studyEnsureInit();
    if (studyState.phase != STUDY_FOCUS) return;
    if (studyState.level == LEVEL_GREEN) return;

    studyState.ignoredCount++;
    sSnoozeEndMs = millis() + STUDY_DEFAULT_SNOOZE_SEC * 1000UL;
    studyState.snoozeRemainingSec = STUDY_DEFAULT_SNOOZE_SEC;
    studyState.level = LEVEL_GREEN;
    studyState.alertMask = 0;
}

// 结束本次学习：回到 IDLE，但保留 studyElapsed/longest/completedRests/ignoredCount，
// 让电脑端在用户结束学习后仍能读取统计并生成报告。
void studyEndSession()
{
    studyEnsureInit();
    if (studyState.phase == STUDY_FOCUS) {
        if (studyState.currentFocusSec > studyState.longestFocusSec)
            studyState.longestFocusSec = studyState.currentFocusSec;
    }
    studyState.phase = STUDY_IDLE;
    studyState.running = false;
    studyState.currentFocusSec = 0;
    studyState.restRemainingSec = 0;
    studyState.snoozeRemainingSec = 0;
    studyState.level = LEVEL_GREEN;
    studyClearAlerts();
    sSnoozeEndMs = 0;
    sFocusMsAccum = 0;
    sRestMsAccum = 0;
}

static void studyUpdate(uint32_t nowMs, const SensorData& data)
{
    uint32_t dtMs = nowMs - sStudyLastMs;
    sStudyLastMs = nowMs;
    if (dtMs > 5000UL) dtMs = 5000UL;

    if (studyState.phase == STUDY_FOCUS && studyState.running) {
        sFocusMsAccum += dtMs;
        while (sFocusMsAccum >= 1000UL) {
            sFocusMsAccum -= 1000UL;
            studyState.studyElapsedSec++;
            studyState.currentFocusSec++;
            if (studyState.currentFocusSec > studyState.longestFocusSec)
                studyState.longestFocusSec = studyState.currentFocusSec;
        }
    }

    if (studyState.phase == STUDY_REST) {
        sRestMsAccum += dtMs;
        while (sRestMsAccum >= 1000UL) {
            sRestMsAccum -= 1000UL;
            if (studyState.restRemainingSec > 0) studyState.restRemainingSec--;
            if (studyState.restRemainingSec == 0) break;
        }
        if (studyState.restRemainingSec == 0) {
            studyState.completedRests++;
            studyEndRest();
        }
    }

    bool snoozed = (sSnoozeEndMs > nowMs);
    bool focusing = (studyState.phase == STUDY_FOCUS && studyState.running);

    if (focusing) {
        // ---- 生理/久坐规则：只在有效传感器数据上累计，无效时清零 ----
        if (data.hrvValid && data.hrv > 0.0f &&
            studyState.hrvLowMs > 0 &&
            data.hrv < (float)studyState.hrvLowMs) {
            sHrvLowMs += dtMs;
            if (sHrvLowMs > STUDY_ALERT_HOLD_MS) sHrvLowMs = STUDY_ALERT_HOLD_MS;
        } else {
            sHrvLowMs = 0;
        }

        if ((data.ppgValid || data.ecgValid) &&
            data.heartRate > (float)studyState.hrMaxBpm) {
            sHrHighMs += dtMs;
            if (sHrHighMs > STUDY_ALERT_HOLD_MS) sHrHighMs = STUDY_ALERT_HOLD_MS;
        } else {
            sHrHighMs = 0;
        }

        if (data.motionValid && !data.moving) {
            sSedentaryMs += dtMs;
            uint32_t limit = studyState.sedentarySec * 1000UL;
            if (limit < 10000UL) limit = 10000UL;
            if (sSedentaryMs > limit) sSedentaryMs = limit;
        } else {
            sSedentaryMs = 0;
        }

        uint8_t mask = 0;
        if (sHrvLowMs >= STUDY_ALERT_HOLD_MS) mask |= STUDY_ALERT_HRV_LOW;
        if (sHrHighMs >= STUDY_ALERT_HOLD_MS) mask |= STUDY_ALERT_HR_HIGH;
        if (studyState.sedentarySec > 0 &&
            sSedentaryMs >= studyState.sedentarySec * 1000UL) {
            mask |= STUDY_ALERT_SEDENTARY;
        }

        studyState.alertMask = snoozed ? 0 : mask;

        if (snoozed) {
            studyState.snoozeRemainingSec = (sSnoozeEndMs - nowMs + 999UL) / 1000UL;
            studyState.level = LEVEL_GREEN;
        } else {
            studyState.snoozeRemainingSec = 0;
            bool over = (studyState.currentFocusSec >= studyState.focusTargetSec);
            if (over || mask != 0) {
                studyState.level =
                    (studyState.ignoredCount >= 2) ? LEVEL_RED : LEVEL_YELLOW;
            } else {
                studyState.level = LEVEL_GREEN;
            }
        }
    } else {
        // 暂停、休息或空闲：暂停生理/久坐判断，避免误报
        sHrvLowMs = 0;
        sHrHighMs = 0;
        sSedentaryMs = 0;
        studyState.alertMask = 0;
        studyState.snoozeRemainingSec = 0;
        if (studyState.phase == STUDY_FOCUS || studyState.phase == STUDY_REST ||
            studyState.phase == STUDY_IDLE) {
            studyState.level = LEVEL_GREEN;
        }
    }
}

void updateStudyState()
{
    studyEnsureInit();
    studyUpdate(millis(), sensorData);
}
