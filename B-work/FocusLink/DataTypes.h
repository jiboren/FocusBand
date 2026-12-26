#ifndef FOCUSLINK_DATATYPES_H
#define FOCUSLINK_DATATYPES_H

#include <stdint.h>
#include <stdbool.h>

/*
 * FocusLink 公共数据接口（成员 C 维护，A/B/C 共用）
 * ----------------------------------------------------------------------------
 * 成员 A：在 Sensors.cpp 中定义 sensorData，并由 updateSensors() 更新。
 * 成员 B：在 DisplayUI.cpp 中定义 deviceState，由 updateDisplay() 读取电池并更新；
 *         UI 只读 sensorData / studyState / deviceState 的快照。
 * 成员 C：在 StudyManager.cpp 中定义 studyState，由 updateStudyState() 更新；
 *         在 Communication.cpp 中读取三个全局量，生成 JSON / 网页 / 报告。
 *
 * 约定：
 *   1. 三个全局量只允许各自负责人写，其他模块读；
 *   2. SensorData 的字段名和顺序以本文件为准；
 *   3. sampleSeq 由 A 在每次产生新的心电采样时自增，B 用它避免重复绘制同一点；
 *   4. 任何无效数据都要把对应的 Valid 位置为 false，B/C 会据此显示 "--" 或暂停判断。
 */

// 开发/联调模式：把专注/休息时间缩短到秒级，便于在 10 小时内演示。
// 正式演示前改为 0，恢复 45 分钟专注 / 10 分钟休息。
#ifndef FOCUSLINK_DEMO_MODE
#define FOCUSLINK_DEMO_MODE 1
#endif

// 手环端 UI 参数
#define FOCUSLINK_ECG_RING_SIZE      512   // 主循环写入、UI 任务读取的心电环形缓冲
#define FOCUSLINK_ECG_PLOT_POINTS    200   // 心电页面显示的点数
#define FOCUSLINK_ENV_PLOT_POINTS     60   // 环境页面趋势点数
#define FOCUSLINK_UI_REFRESH_MS       50   // UI 刷新周期（约 20 fps）

struct SensorData {
    float heartRate;       // 心率（BPM）
    float spo2;            // 血氧（%）
    float hrv;             // 心率变异性（RMSSD，ms）
    int ecg;               // 心电原始值（ADS1115 原始码或 ADC 值）
    long environment;      // 环境光学信号（MAX30105 原始/处理后数值）
    bool moving;           // 是否检测到活动
    bool motionValid;      // 活动传感器是否可用
    bool ecgValid;         // 心电是否有效
    bool ppgValid;         // 光学信号（心率/血氧）是否有效
    bool hrvValid;         // HRV 是否有效
    bool environmentValid; // 环境数据是否有效
    uint32_t sampleSeq;    // A 每产生一个新的心电采样就 +1
};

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

// StudyState.alertMask 的位定义（由 StudyManager.cpp 计算）
#define STUDY_ALERT_HRV_LOW    0x01   // HRV 持续偏低，辅助休息提醒
#define STUDY_ALERT_HR_HIGH    0x02   // 心率持续超过上限，提示静止后复测
#define STUDY_ALERT_SEDENTARY  0x04   // 久坐/低活动

struct StudyState {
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
    uint8_t alertMask;             // STUDY_ALERT_* 位组合；0 表示无生理/久坐告警
    uint16_t hrMaxBpm;             // 心率上限（用户可设定）
    uint16_t hrvLowMs;             // HRV 低值（用户可设定）
    uint32_t sedentarySec;         // 久坐阈值（秒，用户可设定）
    uint16_t ignoredCount;         // 忽略/稍后提醒次数
    uint16_t completedRests;       // 已完成休息次数
    uint32_t snoozeRemainingSec;   // 稍后提醒剩余秒数（0 表示无）
    char taskName[32];             // 任务名，例如 "Math Review"
};

struct DeviceState {
    float batteryVolts;            // 电池电压（V）
    uint8_t batteryPercent;        // 电量百分比（0..100）
    bool charging;                 // 当前是否在充电（本板暂无检测脚，默认 false）
};

// 三个全局量：定义位置见文件头说明。其他模块通过 extern 读取。
extern SensorData sensorData;      // 定义在 Sensors.cpp（成员 A）
extern StudyState studyState;      // 定义在 StudyManager.cpp（成员 C）
extern DeviceState deviceState;    // 定义在 DisplayUI.cpp（成员 B）

#endif // FOCUSLINK_DATATYPES_H
