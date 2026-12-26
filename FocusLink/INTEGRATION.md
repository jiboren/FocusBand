# B 集成说明（b-integrate）

本分支基于远程 `main`（已包含 A 的传感器模块和 C 的通信/学习管理模块），新增 B 的圆屏 UI、触摸和驱动。远程 A/C 原有文件不覆盖；仅为了启用 A 的传感器接口，把 `DataTypes.h` 的 `FOCUSLINK_USE_A` 从 0 改为 1。

## 已合并到 `FocusLink/`

- B：`FocusLink.ino`、`BoardConfig.h`、`DisplayUI.*`、`CST816S.*`、`DEV_Config.*`、`GUI_Paint.*`、`LCD_1in28.*`、字体、`Debug.h`、`sketch.yaml`。
- A：保留 `Sensors.*`、`Ecg.*`、`EcgHistory.*`、`MaxBus.h`、`MaxFifo.h`、`Motion.h`、`Optical.h`、`WIRING.md`、`SENSORS.md`。
- C：保留 `DataTypes.h`、`Communication.*`、`StudyManager.*`、`WebPage.h`、`C_SensorContract.h`、`C_EcgHistory.h`。

## B 的适配

- B 的 UI 从旧 `SensorData` 改为 A 的 `SensorSnapshot`；ECG 心率 / 光学脉率分别按 `heartRateValid` / `pulseValid` 显示，SpO2 按 `spo2Valid` 显示。
- A 的 `environment` 是相对光学变化百分比（float），HUD 的环境页和首页已按浮点显示。
- 启动时 B 调用 A 的 `initSensors(SensorOptions)`，循环保持 `updateSensors(); handleTouch(); updateStudyState(); updateCommunication(); updateDisplay();`。
- B 的 UI 不再依赖本地 C 的 `alertMask`/阈值字段；黄/红状态的显示使用远程 C 的 `StudyState.level`。
- 触摸保留坐标轮询软件手势（不依赖 CST816S 的 `gestureID`）；显示帧缓冲仍放在内部 RAM。

## 当前传感器开关

`BoardConfig.h` 中：

- `FOCUSLINK_ENABLE_PPG = 1`
- `FOCUSLINK_ENABLE_MOTION = 1`
- `FOCUSLINK_ENABLE_ECG = 0`（当前 A 的代码走 ADC2；计划改 ADS1115 后再打开）
- `FOCUSLINK_ENABLE_ENV = 0`（等 A 的紫色 MAX 板实机确认）

## 构建结果

- **2.0.17**：成功，`Sketch uses 828397 bytes`，全局变量 64344 bytes。
- **2.0.12**：成功，`Sketch uses 816165 bytes`，全局变量 64124 bytes。
- 没有编译警告。

## 实机验证（2.0.12 烧录）

- COM6 烧录成功，启动日志：WiFi 热点启动、`[UI] touch version=0x00 info=B5 38 02`、`[UI] display ready`、`FocusLink wristband ready.`。
- 手环热点：`FocusLink-Study`（C 的实现，密码每次启动随机）。
- HTTP 验证通过：`GET /` 返回 200（28800 bytes），`GET /state` 返回 200（827 bytes）。
- `/state` 实测：电池 92%、`motionValid=true`；绿板 MAX 未接，`ppgOnline=false`（`ppgErrors=74`）；`ecgEnabled=false`、`environmentEnabled=false`。
- A 的 motion 已经通过 `motionValid=true` 验证；绿板光学和 ECG 仍需对应硬件。
- 屏幕和触摸的手势效果需要人工目视/触摸确认。

## 下一步

1. A 将 ECG 从 ADC2 改为 ADS1115，并验证 WiFi 并发采样。
2. B 在实机上确认屏幕和触摸操作；再打开 ECG/环境开关并接绿板/紫板。
3. C 的远程 `StudyManager` 目前没有本地 B-work 的 HRV/久坐 `alertMask` 规则；需要 C 确认是否补充告警原因字段。
