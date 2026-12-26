#ifndef FOCUSLINK_DISPLAYUI_H
#define FOCUSLINK_DISPLAYUI_H

#include "DataTypes.h"

/*
 * DisplayUI.h —— 成员 B 的公开接口
 * ----------------------------------------------------------------------------
 * 统一调用方式（主循环）：
 *   initDisplay();    // 只调用一次：初始化屏幕/触摸，并启动 UI 渲染任务
 *   handleTouch();    // 主循环反复调用：非阻塞读触摸；页面切换；调用 StudyManager
 *   updateDisplay();  // 主循环反复调用：读取电池、发布快照、把新心电采样送入 UI 任务
 *
 * 说明：
 *   - 实际绘制/SPI 刷屏在独立的 UI 任务（核心 0，约 20 fps）中完成，
 *     因此 updateDisplay() 不会阻塞 200 Hz 的传感器采样；
 *   - 页面状态由 B 内部管理；学习状态由成员 C 的 StudyManager 管理；
 *   - 触摸使用板载 I2C（GPIO6/7），与 A 的传感器（Wire1 + TCA9548A）分开。
 */

void initDisplay();
void updateDisplay();
void handleTouch();

#endif // FOCUSLINK_DISPLAYUI_H
