#ifndef FOCUSLINK_BOARDCONFIG_H
#define FOCUSLINK_BOARDCONFIG_H

/*
 * BoardConfig.h —— 成员 B 维护的硬件引脚与总线配置
 * ----------------------------------------------------------------------------
 * 开发板：Waveshare ESP32-S3-Touch-LCD-1.28
 *   - 屏幕：GC9A01A，SPI
 *   - 触摸：CST816S，I2C（GPIO6/7）
 *   - 板载 IMU：QMI8658，和触摸共用 I2C（GPIO6/7）
 *   - 电池：P1 MX1.25，3.7V；GPIO1 经 200k/100k 分压测电压
 *
 * 外接总线（必须和触摸分开）：
 *   - Wire  (I2C0) GPIO6/7 : 触摸 + QMI8658（B 初始化，A 的 motion 只读，不要重复 begin）
 *   - 传感器总线按 A 的 FocusLink/WIRING.md：
 *       GPIO17/18 : 绿色 MAX 板（SDA/SCL）
 *       GPIO21/33 : 紫色 MAX 板（SDA/SCL）
 *       GPIO15    : AD8232 OUTPUT（当前 A 的 SensorCheck 用 ADC2）
 *       GPIO16    : AD8232 LO+
 *
 * 心电默认关闭。现有 A 驱动直读 GPIO15，尚未接入 ADS1115。
 * 仅在实验室用模拟信号源对照 Wi-Fi 开关测试 ADC2，详见 WIRING.md。
 *
 * 引脚占用：
 *   GPIO15/16 : AD8232 OUTPUT / LO+
 *   GPIO17/18 : 绿色 MAX I2C
 *   GPIO21/33 : 紫色 MAX I2C
 *   GPIO1     : 电池分压 ADC
 *   GPIO4/5   : 板载 MOSFET（GPIO5 与触摸 INT 共用，谨慎）
 */

#define BOARD_LCD_DC            8
#define BOARD_LCD_CS            9
#define BOARD_LCD_CLK          10
#define BOARD_LCD_MOSI         11
#define BOARD_LCD_MISO         12
#define BOARD_LCD_RST          14
#define BOARD_LCD_BL            2

#define BOARD_TOUCH_SDA         6
#define BOARD_TOUCH_SCL         7
#define BOARD_TOUCH_RST        13
#define BOARD_TOUCH_IRQ         5

#define BOARD_BAT_ADC_PIN       1
#define BOARD_BAT_DIVIDER       3.0f   // 200k / (100k + 200k) 的倒数

#define BOARD_SENSOR_GREEN_SDA    17
#define BOARD_SENSOR_GREEN_SCL    18
#define BOARD_SENSOR_PURPLE_SDA   21
#define BOARD_SENSOR_PURPLE_SCL   33

#define BOARD_AD8232_OUTPUT    15
#define BOARD_AD8232_LO_PLUS   16
#define BOARD_AD8232_LO_MINUS  33   // 只在不接紫色 MAX 时可选

#define BOARD_ADS1115_ADDR     0x48
#define BOARD_ADS1115_ECG_CH   0      // 单端 A0，计划中

// Keep the two MAX modules on different buses. No external ADC is required
// for the default PPG + IMU test. Use Wi-Fi off only for the comparison run.
#ifndef FOCUSLINK_ENABLE_WIFI
#define FOCUSLINK_ENABLE_WIFI 1
#endif
#ifndef FOCUSLINK_ENABLE_PPG
#define FOCUSLINK_ENABLE_PPG 1
#endif
#ifndef FOCUSLINK_ENABLE_MOTION
#define FOCUSLINK_ENABLE_MOTION 1
#endif
#ifndef FOCUSLINK_ENABLE_ECG
#define FOCUSLINK_ENABLE_ECG 0
#endif
#ifndef FOCUSLINK_ENABLE_ENV
#define FOCUSLINK_ENABLE_ENV 0
#endif

#endif // FOCUSLINK_BOARDCONFIG_H
