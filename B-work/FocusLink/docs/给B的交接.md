# 给成员 B：手环端交接

> 目标：手环能独立开机、显示真实数据、触摸切页、响应电脑控制、电池工作。  
> 当前 B 的代码已经写好并编译通过；下一步是**实物烧录与验收**。

## 1. 交付文件

```text
FocusLink.ino       主程序（B）
BoardConfig.h       引脚/总线/TCA/ADS1115 分配（B）
DisplayUI.h/.cpp    圆屏 UI、触摸、页面、电池、UI 任务（B）
DEV_Config.*        Waveshare 官方板级驱动（B 带入）
LCD_1in28.*         GC9A01A 圆屏驱动（B 带入）
GUI_Paint.*         绘图库（B 带入）
font8/12/16/20/24   字库（B 带入）
CST816S.*           CST816S 触摸驱动（B 带入）
```

`DisplayUI.cpp` 依赖 C 的 `StudyManager.h`（交互函数）和 `DataTypes.h`；C 的通信/规则/网页已接入，A 的传感器仍是模拟文件，保证能整体编译。

## 2. 公开接口

```cpp
void initDisplay();     // setup 调一次：屏、触摸、UI 任务
void handleTouch();     // loop 中调用：非阻塞触摸、页面切换、调用 StudyManager
void updateDisplay();   // loop 中调用：电池、快照、心电入队
```

主循环：

```cpp
updateSensors();
handleTouch();
updateStudyState();
updateCommunication();
updateDisplay();
delay(1);
```

## 3. 界面与手势

页面：HOME → VITALS → ECG → AIR → BREATH → HELP

| 页面 | 内容 |
|---|---|
| HOME | 计时、进度环、HR/SpO2、HRV、AIR、电池、三色状态 |
| VITALS | 大号 HR/SpO2/HRV |
| ECG | 滚动心电波形、HR、HRV、LEADS OFF |
| AIR | 环境趋势、ENV、MOVE/STILL、电池电压 |
| BREATH | 4s 吸/4s 呼圆环、休息倒计时 |
| HELP | 手势说明 |

| 手势 | 动作 |
|---|---|
| 单击 HOME/BREATH | 开始/暂停；休息中结束休息 |
| 单击其它页 | 回 HOME |
| 双击 | 开始/结束休息 |
| 左右滑 | 切页 |
| 长按 | 黄/红提醒时稍后提醒 |
| HOME 下滑 | 结束本次学习（保留统计） |

默认 `FOCUSLINK_DEMO_MODE=1`：专注 20s、休息 10s、稍后提醒 8s，方便演示；正式前改 0。

## 4. 并发结构

- 主循环核心 1：A 的 `updateSensors()`、B 的 `handleTouch()`/`updateDisplay()`、C 的 `updateStudyState()`/`updateCommunication()`。
- UI 任务核心 0：只负责绘制和 SPI 刷屏，约 20 fps。
- 主循环通过 `uiPublish()` 发布 `sensorData/studyState/deviceState` 快照，通过 `uiPushEcg()` 送心电采样；快照/环形缓冲用 spinlock 保护。
- 因此 SPI 刷屏不会阻塞 200 Hz 心电采样。不要改回“在 loop 里直接整屏刷”的写法，否则 A 的采样会抖。

## 5. 硬件

- 板：Waveshare ESP32-S3-Touch-LCD-1.28（GC9A01A + CST816S + QMI8658）。
- 触摸/IMU：Wire 6/7；B 初始化；A 不要再 `Wire.begin()`。
- 传感器：Wire1 15/16 + TCA9548A；ch0 MAX30105、ch1 MAX30102、ch2 ADS1115。
- AD8232：经 ADS1115（WiFi 与 ADC2 冲突），LO+/LO- 可接 18/21。
- 电池：P1 MX1.25；GPIO1 分压 ×3；本板无充电检测脚，`charging` 固定 false。
- 详细引脚见 `BoardConfig.h`。

## 6. 编译/烧录

- Arduino IDE + ESP32 core 2.0.17；板型 ESP32S3 Dev Module；Flash 16MB、**PSRAM QSPI（enabled）**、Flash QIO、Partition 16M (3MB APP/9MB FATFS)、**USB CDC On Boot Disabled**。
- 已编译：`dist/FocusLink-merged.bin`（0x0 烧录）和 `dist/FocusLink-app.bin`（0x10000）。
- 串口 115200。
- 如果看到 `VCRUNTIME140.dll` 解压失败：是 esptool.exe 临时目录权限/沙箱问题，不是包坏了；见 README 第 7 节。
- 如果看到 `filename or extension is too long`：工程路径太深，放短路径或用 `subst X:`。

## 7. B 的验收清单（上板后逐项打勾）

- [ ] 开机屏幕亮，显示 HOME，无花屏/错位。
- [ ] 触摸单击/双击/左右滑/长按响应，页面切换正常。
- [ ] 首页计时、三色状态、进度环显示；双击进入休息后自动到 BREATH，结束后回 HOME。
- [ ] 心电页有滚动波形（A 提供真实数据后）；无数据时显示 LEADS OFF/WAITING。
- [ ] 环境页有趋势；呼吸页圆环随 8s 周期变化。
- [ ] 电池电压显示；拔掉 USB 后系统继续运行。
- [ ] 接上电脑热点/网页后，电脑控制开始/暂停/休息，手环同步（C 完成后）。
- [ ] 连续运行 10 分钟无重启/卡死；A 的采样不因刷屏严重抖动。

## 8. 已知待办

- 实物已烧录并启动（COM6、C 的 WiFi/HTTP 已实测）；屏幕/触摸/电池仍待人工确认。
- 屏幕 UI 目前为英文短标签；中文需要另做字库/LVGL。
- 200mAh 电池 + WiFi + 屏幕需实测峰值；必要时并 470µF 或换同接口更大电池。
- B 外观/手带固定未做。
- 结束学习的统计依赖 C 的 `/report` 在结束前读取；PC 端要保存快照。
