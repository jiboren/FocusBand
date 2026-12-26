#ifndef FOCUSLINK_SENSORS_H
#define FOCUSLINK_SENSORS_H

#include "DataTypes.h"

/*
 * Sensors.h —— 成员 A 的公开接口
 * ----------------------------------------------------------------------------
 * 统一调用方式（主循环会调用）：
 *   initSensors();    // 只调用一次，初始化传感器和内部状态
 *   updateSensors();  // 主循环反复调用；用 millis() 控制自己的采样周期
 *
 * 成员 A 在 Sensors.cpp 中定义 sensorData，并在 updateSensors() 中更新：
 *   - 心电：AD8232 -> ADS1115 -> I2C（不要直接接 GPIO15~18，WiFi 会占用 ADC2）
 *   - 血氧/脉率：MAX30102
 *   - 环境：MAX30105
 *   - 活动：板载 QMI8658（可选）
 *   - 每产生一个新的心电采样，sensorData.sampleSeq++
 *
 * 本文件目前由成员 B 放了一个模拟实现（Sensors.cpp），方便在没有真实传感器时
 * 联调屏幕/触摸/学习逻辑；成员 A 直接替换 Sensors.cpp 即可，接口不要改。
 */

void initSensors();
void updateSensors();

#endif // FOCUSLINK_SENSORS_H
