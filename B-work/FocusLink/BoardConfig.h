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
 *   - Wire  (I2C0) GPIO6/7  : 触摸 + QMI8658（B 初始化，A 只读，不要重复 begin）
 *   - Wire1 (I2C1) GPIO15/16 : TCA9548A，A 的 MAX30105/MAX30102/ADS1115 走这里
 *
 * 为什么要 TCA9548A：
 *   MAX30105 和 MAX30102 的 I2C 地址都是 0x57，不能挂同一路。
 *
 * 为什么 AD8232 不能直接接 GPIO17：
 *   WiFi 启动后 ESP32-S3 的 ADC2（GPIO11~20）会被 WiFi 占用，
 *   AD8232 的模拟输出必须进 ADS1115（I2C，16 位），再通过 TCA 通道 2 读取。
 *   AD8232 的 LO+/LO- 是数字输出，可以接 GPIO18/21（不占 ADC）。
 *
 * 引脚占用：
 *   GPIO15/16 : Wire1 -> TCA9548A
 *   GPIO17    : 空闲（不要用于 ADC）
 *   GPIO18    : AD8232 LO+（数字输入，可选）
 *   GPIO21    : AD8232 LO-（数字输入，可选）
 *   GPIO33    : 空闲（可扩展蜂鸣器/振动电机）
 *   GPIO4/5   : 板载 MOSFET（GPIO5 与触摸 INT 共用，谨慎）
 *   GPIO1     : 电池分压 ADC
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

#define BOARD_SENSOR_SDA       15
#define BOARD_SENSOR_SCL       16

#define BOARD_TCA9548A_ADDR    0x70
#define BOARD_TCA_CH_MAX30105  0
#define BOARD_TCA_CH_MAX30102  1
#define BOARD_TCA_CH_ADS1115   2

#define BOARD_AD8232_LO_PLUS   18
#define BOARD_AD8232_LO_MINUS  21

#define BOARD_ADS1115_ADDR     0x48
#define BOARD_ADS1115_ECG_CH   0      // 单端 A0

#endif // FOCUSLINK_BOARDCONFIG_H
