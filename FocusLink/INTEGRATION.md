# FocusLink 联调说明

[B 的集成提交](https://github.com/jiboren/FocusBand/commit/20d9548) 将手环界面接入 A 的传感器与 C 的通信、计时模块。[B 的测试记录](https://github.com/jiboren/FocusBand/commit/f3209a1) 对应修复前的固件。下方分别列出两版的验证结果。

**本次修复已在电脑上通过检查，尚未烧录。** 第一次联调先使用裸主板。保持红板、紫板、电池和电极线断开，接外设前先看 [Rev3 接线核对单](WIRING.md)。

## 已合并到 `FocusLink/`

- B：`FocusLink.ino`、`BoardConfig.h`、`DisplayUI.*`、`CST816S.*`、`DEV_Config.*`、`GUI_Paint.*`、`LCD_1in28.*`、字体、`Debug.h`、`sketch.yaml`。
- A：保留 `Sensors.*`、`Ecg.*`、`EcgHistory.*`、`MaxBus.h`、`MaxFifo.h`、`Motion.h`、`Optical.h`、`WIRING.md`、`SENSORS.md`。
- C：保留 `DataTypes.h`、`Communication.*`、`StudyManager.*`、`WebPage.h`、`C_SensorContract.h`、`C_EcgHistory.h`。

## 当前固件的行为

- B 的 UI 从旧 `SensorData` 改为 A 的 `SensorSnapshot`；ECG 心率 / 光学脉率分别按 `heartRateValid` / `pulseValid` 显示，SpO2 按 `spo2Valid` 显示。
- A 的 `environment` 是相对光学变化百分比（float），HUD 的环境页和首页已按浮点显示。
- 启动时先初始化热点和计时，再初始化屏幕、触摸和传感器。每次循环先更新传感器并处理触摸，Wi-Fi 开启时由 `updateCommunication()` 推进计时，关闭时直接调用 `updateStudyState()`。最后更新显示。
- B 的 UI 不再依赖本地 C 的 `alertMask`/阈值字段；黄/红状态的显示使用远程 C 的 `StudyState.level`。
- 触摸保留坐标轮询软件手势（不依赖 CST816S 的 `gestureID`）；显示帧缓冲仍放在内部 RAM。
- 触摸和板载 IMU 共用 GPIO6/7，总线只初始化一次。在 350 ms 单击等待期间，网页或计时器若已切换学习状态，丢弃该次过期单击。
- 修复 RGB565 清屏多写 480 字节的问题。横纵坐标达到 240 时拒绝写入。SPI 发送采用 `writeBytes`，避免回读数据覆盖图像。若帧缓冲分配失败，串口会报告原因，主循环仍可运行。
- 屏幕和网页独立读取 ECG 缓存，屏幕遇到无效点或缺样会断开曲线。关闭心电时显示 `ECG OFF`。

## 当前传感器开关

`BoardConfig.h` 中：

- `FOCUSLINK_ENABLE_PPG = 1`
- `FOCUSLINK_ENABLE_MOTION = 1`
- `FOCUSLINK_ENABLE_ECG = 0`（当前 A 的代码走 ADC2；计划改 ADS1115 后再打开）
- `FOCUSLINK_ENABLE_ENV = 0`（等 A 的紫色 MAX 板实机确认）
- `FOCUSLINK_ENABLE_WIFI = 1`（可关闭用于对照测试）

`DataTypes.h` 中的 `FOCUSLINK_USE_A=1` 选择实际采集接口。`FOCUSLINK_DEMO_MODE=1` 只缩短计时，专注 20 秒、休息 10 秒。没有接入传感器时应显示无效或离线。

## 本次修复的电脑验证

在仓库根目录运行。需要 Python 3、支持 C++17 的 g++ 或 clang++、Node.js 以及装有 ESP32 核心的 Arduino CLI。编译命令使用 `FocusLink/sketch.yaml` 中的板卡配置，不执行烧录。

```sh
python tools/sensors.py test
node tests/web.cjs
python tests/abc/run.py
arduino-cli compile FocusLink
```

- 通过五组传感器测试和 32 项网页检查。新增的 `tests/abc` 运行固件代码，用模拟硬件检查六页绘制、缓冲区边界、SPI、触摸与网页操作冲突、过期数据和波形读取。测试会主动传入两个越界坐标，出现两次边界提示属于预期。
- HTTP 测试模拟每 750 ms 读取一次波形，连续 20 批合计 3750 个样本。另测缓存溢出后的断点。实机采样率和延迟仍待测。
- Arduino-ESP32 2.0.12 和 2.0.17 各完成三组交叉编译及链接，分别为默认配置、额外启用 ECG 与 ENV、再关闭 Wi-Fi。仅用这些配置检查构建，不代表外设已经接通。
- 2.0.17 默认配置另通过 Arduino CLI 编译，程序占用 827437 字节，全局变量占用 63208 字节。

## B 原版的构建记录（20d9548）

- **2.0.17**：成功，`Sketch uses 828397 bytes`，全局变量 64344 bytes。
- **2.0.12**：成功，`Sketch uses 816165 bytes`，全局变量 64124 bytes。
- 没有编译警告。

## B 原版的实机记录（20d9548，2.0.12 烧录）

- COM6 烧录成功，启动日志：WiFi 热点启动、`[UI] touch version=0x00 info=B5 38 02`、`[UI] display ready`、`FocusLink wristband ready.`。
- 手环热点：`FocusLink-Study`（C 的实现，密码每次启动随机）。
- HTTP 验证通过：`GET /` 返回 200（28800 bytes），`GET /state` 返回 200（827 bytes）。
- `/state` 实测：电池 92%、`motionValid=true`；绿板 MAX 未接，`ppgOnline=false`（`ppgErrors=74`）；`ecgEnabled=false`、`environmentEnabled=false`。
- A 的 motion 已经通过 `motionValid=true` 验证；绿板光学和 ECG 仍需对应硬件。
- 屏幕和触摸的手势效果需要人工目视/触摸确认。

## 下一步

1. **B** 在裸主板上复测新版，记录提交号和核心版本。检查六页左右滑动、主页单击开始与暂停、双击休息、提醒时长按推迟、主页下滑结束。检查切页、休息返回和反复刷新时有无黑屏或重启。
2. **C 与 B** 从 115200 波特率串口读取本次热点密码和 IP。按 [通信 #2](https://github.com/jiboren/FocusBand/issues/2) 和 [联调 #3](https://github.com/jiboren/FocusBand/issues/3) 验证网页与触摸双向控制、断网继续计时、重连和报告。确认是否补充 HRV 或久坐告警原因字段。
3. **A** 对比静置和活动时的 IMU 结果（[#1](https://github.com/jiboren/FocusBand/issues/1)），再单接绿板，检查 `ppgOnline`、`ppgSamples`、移开后失效及恢复。紫板独立接线验证（[#4](https://github.com/jiboren/FocusBand/issues/4)）。
4. **A 与 B** 暂停红板上电，断电检查 3.3V 对地、SDN 旁的 103 电阻及其两端连接。确认接线后仅用 ECG 模拟器对比 Wi-Fi 开关时的 `adcErrors`、`missedSamples` 和 `maxIntervalMs`。ADS1115 属于待验证的替代方案，当前代码仍直接读取 GPIO15（[#5](https://github.com/jiboren/FocusBand/issues/5)）。不要用人体电极做台架测试。
