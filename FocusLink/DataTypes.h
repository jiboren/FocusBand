#ifndef FOCUSLINK_DATATYPES_H
#define FOCUSLINK_DATATYPES_H

#include <stdint.h>
#include <stdbool.h>

#include "Sensors.h"
// One sensor contract. UI and HTTP each take their own thread-safe snapshot.
using SensorData = SensorSnapshot;

// 开发/联调模式：把专注/休息时间缩短到秒级，便于在 10 小时内演示。
// 正式演示前改为 0，恢复 45 分钟专注 / 10 分钟休息。
#ifndef FOCUSLINK_DEMO_MODE
#define FOCUSLINK_DEMO_MODE 1
#endif

// 手环端 UI 参数
#define FOCUSLINK_ECG_PLOT_POINTS    200   // 心电页面显示的点数
#define FOCUSLINK_ENV_PLOT_POINTS     60   // 环境页面趋势点数
#define FOCUSLINK_UI_REFRESH_MS       50   // UI 刷新周期（约 20 fps）

enum StudyPhase {
    STUDY_IDLE = 0,
    STUDY_FOCUS = 1,
    STUDY_REST = 2
};

enum ReminderLevel {
    LEVEL_GREEN = 0,   // 正常学习
    LEVEL_YELLOW = 1,  // 建议休息
    LEVEL_RED = 2      // 强化提醒
};

#ifndef FOCUSLINK_USE_A
#define FOCUSLINK_USE_A 1
#endif
#if FOCUSLINK_USE_A != 1
#error "ABC uses A drivers. For simulated sensors use the separate BC sketch."
#endif
struct StudyState {
    bool ended;
    uint32_t rev, restElapsedSec;
    const char* origin;
    char memo[481];
    StudyPhase phase;
    bool running;                  // 专注计时是否在跑（休息时通常为 false）
    uint32_t studyElapsedSec;      // 本次有效专注累计秒数（不含休息）
    uint32_t currentFocusSec;      // 当前连续专注秒数（休息后归零）
    uint32_t longestFocusSec;      // 本次最长连续专注秒数（报告用）
    uint32_t focusTargetSec;       // 单次专注目标（例如 45 分钟）
    uint32_t restRemainingSec;     // 休息剩余秒数
    uint32_t restTargetSec;        // 单次休息目标（例如 10 分钟）
    uint32_t totalTargetSec;       // 本次学习计划总时长（例如 120 分钟）
    ReminderLevel level;           // 三色状态
    uint16_t ignoredCount;         // 忽略/稍后提醒次数
    uint16_t completedRests;       // 已完成休息次数
    uint32_t snoozeRemainingSec;   // 稍后提醒剩余秒数（0 表示无）
    char taskName[121];             // 任务名，例如 "Math Review"
};

struct DeviceState {
    float batteryVolts;            // 电池电压（V）
    uint8_t batteryPercent;        // 电量百分比（0..100）
    bool charging;                 // 当前是否在充电（本板暂无检测脚，默认 false）
};

extern StudyState studyState;      // 定义在 StudyManager.cpp（成员 C）
extern DeviceState deviceState;    // 定义在 DisplayUI.cpp（成员 B）

#endif // FOCUSLINK_DATATYPES_H
