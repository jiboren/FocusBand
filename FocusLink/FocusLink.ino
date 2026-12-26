/*
 * FocusLink 智学环 —— 手环端最终主程序（成员 B 负责合并与烧录）
 * ----------------------------------------------------------------------------
 * 分工约定：
 *   成员 A：Sensors.h / Sensors.cpp        -> initSensors(), updateSensors(), getSensorSnapshot()
 *   成员 B：FocusLink.ino / DisplayUI.* / BoardConfig.h（集成，不覆盖 A/C 模块）
 *   成员 C：Communication.* / StudyManager.* / DataTypes.h / WebPage.h
 *
 * 主循环顺序与团队约定一致：
 *   updateSensors(); handleTouch(); updateStudyState();
 *   updateCommunication(); updateDisplay();
 *
 * setup() 顺序注意：WiFi 必须在 UI 任务启动前初始化。实测在 core 2.0.17 上，
 * 先 initDisplay() 再 WiFi.mode() 会触发 heap_tlsf.c 断言，所以这里是
 * initCommunication() -> initDisplay() -> initSensors()；主循环顺序不变。
 *
 * 注意：
 *   - 不要在本文件重复定义 setup()/loop()，也不要再定义 sensorData/studyState/
 *     deviceState/BlackImage（分别由 A/B/C 的 .cpp 定义）；
 *   - 各模块内部用 millis() 管理周期，避免长时间 delay()；
 *   - 手环是计时和状态的唯一来源，电脑断开后仍可独立运行。
 */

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

    initCommunication();  // C：先起 WiFi/HTTP，避免显示任务运行后再初始化 WiFi 时堆状态异常
    initDisplay();        // B：屏幕/触摸/UI 任务，同时初始化触摸/IMU 共用的 Wire
    SensorOptions opt;
    opt.ppg = FOCUSLINK_ENABLE_PPG;
    opt.motion = FOCUSLINK_ENABLE_MOTION;
    opt.ecg = FOCUSLINK_ENABLE_ECG;
    opt.environment = FOCUSLINK_ENABLE_ENV;
    if (!initSensors(opt)) Serial.println("[SENSORS] init failed");

    Serial.println("FocusLink wristband ready.");
#if FOCUSLINK_DEMO_MODE
    Serial.println("DEMO MODE: focus=20s rest=10s");
#endif
}

void loop()
{
    updateSensors();
    handleTouch();
    updateStudyState();
    updateCommunication();
    updateDisplay();

    delay(1); // 让出 CPU 给 WiFi/系统任务；不要改成长时间 delay
}
