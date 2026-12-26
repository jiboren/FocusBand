FocusLink 手环端固件（B + C）
================================

文件
----
FocusLink-merged.bin  : 完整合并镜像，从 0x0 烧录（含 bootloader + 分区 + 应用）
FocusLink-app.bin     : 仅应用本体，从 0x10000 烧录（bootloader/分区已存在时）

烧录合并镜像（Windows，示例）
-----------------------------
1) 安装 esptool（或使用 Arduino-ESP32 包里的 esptool.exe）
2) 连接 USB-C，确认 COM 口
3) 运行：

   esptool.exe --chip esp32s3 --port COMx --baud 921600 write_flash 0x0 FocusLink-merged.bin

如果 921600 不稳定，降到 460800 或 115200。
如果进不了下载模式：按住 BOOT -> 按一下 RESET -> 松开 RESET -> 松开 BOOT -> 重新烧录。

Arduino IDE 直接烧录
--------------------
打开 FocusLink.ino，选择：
  Board: ESP32S3 Dev Module
  Flash Size: 16MB
  PSRAM: QSPI PSRAM (enabled)
  Flash Mode: QIO
  Partition Scheme: 16M Flash (3MB APP/9MB FATFS)
  USB Mode: Hardware CDC and JTAG
  USB CDC On Boot: Disabled

注意：WiFi 必须在显示/UI 任务启动前初始化；仓库里的 setup() 已经是
initCommunication() -> initDisplay() -> initSensors()，主循环顺序不变。

构建环境
--------
本次编译：Arduino-ESP32 2.0.17（esp32:esp32:esp32s3）
程序约 847 KB (26%)，RAM 约 49 KB (15%)（最终版 847696 bytes，合并镜像 913232 bytes）。
当前默认 FOCUSLINK_DEMO_MODE=1（专注 20s / 休息 10s / 久坐 30s），
正式演示前把 DataTypes.h 中该宏改为 0。
串口监视器：115200

圆屏 UI
-------
B 的 6 个页面已美化：HOME 的 7 段计时/进度环/状态胶囊、VITALS 的图标卡片、
ECG 的波形卡和光晕、AIR 的填充趋势图、BREATH 的发光呼吸圆和进度弧、
HELP 的图标手势说明。
显示帧缓冲使用内部 RAM（MALLOC_CAP_INTERNAL），不能用 ps_malloc；
否则 SPI 刷屏会读到全 0，屏幕黑。GUI_Paint.cpp 的文字前景/背景色已修正。
触屏已改为轮询 CST816S 的 X/Y/points 并软件识别单击/双击/长按/滑动，
不再依赖部分固件恒为 NONE 的 gestureID；启动日志会打印 touch version/info。
预览图：docs/ui-preview.png。

电脑端使用
----------
手环上电后创建热点：
  SSID: FocusLink
  密码: focuslink123
电脑连接热点，浏览器打开 http://192.168.4.1/
不需要外网；电脑端页面由手环提供。
接口：GET / /state /ecg /report，POST /control /settings。
默认阈值：心率上限 120 BPM、HRV 低值 30 ms、久坐 30 s（演示模式）。
网页本地预览：web/index.html?mock=1。

注意
----
- 本二进制包含 A 的模拟传感器数据；真实传感器需 A 替换 Sensors.cpp 后重新编译。
- C 的 WiFi/HTTP、网页、HRV/心率/久坐规则、报告统计已接入。
- 这块 Waveshare 板上的 ESP32-S3R2 是 2MB Quad SPI PSRAM，不是 OPI；
  选错 OPI 会在启动时报 `opi psram: PSRAM ID read error`，屏幕不亮。
- 已在 COM6 的实物上烧录并测过 HTTP 端点、阈值同步和告警/稍后提醒；
  屏幕/触摸/电池仍建议人工确认一遍。
- 电脑端报告归档存在浏览器 localStorage（最近 30 条），可导出 JSON。
