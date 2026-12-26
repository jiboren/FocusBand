#ifndef FOCUSLINK_BOARDCONFIG_H
#define FOCUSLINK_BOARDCONFIG_H

// Waveshare ESP32-S3-Touch-LCD-1.28 Rev3. A direct connection test.
// Set to 1 only after confirming the wiring in WIRING.md. Disconnect power first.
#ifndef FOCUSLINK_ENABLE_WIFI
#define FOCUSLINK_ENABLE_WIFI 1  // Set to 0 for a matched ECG control run.
#endif
#ifndef FOCUSLINK_ENABLE_ECG
#define FOCUSLINK_ENABLE_ECG 0
#endif
#ifndef FOCUSLINK_ENABLE_ENV
#define FOCUSLINK_ENABLE_ENV 0
#endif
#ifndef FOCUSLINK_ENABLE_PPG
#define FOCUSLINK_ENABLE_PPG 1
#endif
#ifndef FOCUSLINK_ENABLE_IMU
#define FOCUSLINK_ENABLE_IMU 1
#endif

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

// Fixed pin map in A's Sensors.cpp and MaxBus.h. No external I2C multiplexer.
// GPIO15 = AD8232 OUTPUT, GPIO16 = LO+, LO- is NOT monitored in this build.
// GPIO17/18 = green SDA/SCL (Wire1), GPIO21/33 = purple SDA/SCL (software).
// GPIO6/7 = touch and QMI8658 (Wire).

#endif // FOCUSLINK_BOARDCONFIG_H
