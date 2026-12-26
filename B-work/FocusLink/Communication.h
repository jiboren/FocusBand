#ifndef FOCUSLINK_COMMUNICATION_H
#define FOCUSLINK_COMMUNICATION_H

#include "DataTypes.h"

/*
 * Communication.h —— 成员 C 的公开接口
 * ----------------------------------------------------------------------------
 * 统一调用方式：
 *   initCommunication();   // setup() 中调用一次
 *   updateCommunication(); // 主循环反复调用；保持非阻塞
 *
 * 目标：
 *   - ESP32 创建 WiFi 热点，电脑浏览器访问手环；
 *   - GET  /           电脑端网页
 *   - GET  /state      最新状态 JSON
 *   - POST /control    开始/暂停/继续/结束/休息
 *   - GET  /ecg        一批心电波形
 *   - POST /settings   修改专注/休息/目标时长、任务名
 *   - GET  /report     本次学习报告
 *
 * 成员 C 读取 sensorData / studyState / deviceState，不要自己另起计时器。
 * 注意：WiFi 启用后 ADC2 不可用，因此 AD8232 必须走 ADS1115（见 BoardConfig.h）。
 * 如果 HTTP server 或 WiFi 初始化会阻塞，建议在 Communication.cpp 里单独创建
 * FreeRTOS 任务，updateCommunication() 只做轻量调度，避免拖慢 200 Hz 采样。
 */

void initCommunication();
void updateCommunication();

#endif // FOCUSLINK_COMMUNICATION_H
