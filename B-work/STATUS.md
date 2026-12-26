# B 当前工作快照（未与主线 A/C 新接口合并）

本分支 `b-work` 是 B 当前本地成果的保存点，基于 B 的本地 FocusLink 工程；**不是远程 `main` 上 A/C 最新代码的合并版本**，也没有修改 `main` 上的 A/C 文件。

## 本分支包含

- `FocusLink/`：B 的手环端工程（`FocusLink.ino`、`BoardConfig.h`、`DisplayUI.*`、圆屏/触摸驱动）
  - 圆屏 UI 美化：7 段计时、卡片、图标、ECG 光晕、AIR 填充图、BREATH 灯效和进度弧、Help 图标。
  - 帧缓冲改用内部 RAM（避免 PSRAM 帧缓冲导致 SPI 刷屏全 0/黑屏）。
  - `GUI_Paint.cpp` 修正文字前景/背景色传反。
  - 触摸改为轮询 CST816S X/Y/points 的软件手势（不依赖部分固件恒为 NONE 的 `gestureID`）。
  - WiFi 先于显示任务初始化（避免 core 2.0.17 的 heap 断言）。
  - 为保持当前工程可独立编译，`FocusLink/` 里保留了本次本地联调用的 C 版本（本地 WiFi/HTTP/网页/StudyManager/报告）；它**不是**远程 `main` 上 C 的最新版本。
- `FocusLink/dist/`：本次最终编译的合并镜像和应用镜像。
- `FocusLink/docs/ui-preview.png`：从手环帧缓冲导出的 UI 预览。
- `FocusLink/web/`、`FocusLink/tools/embed_webpage.py`：本地电脑端页面及生成脚本。

## 与远程 `main` 的主要差异（合并前必须处理）

1. 远程 A 使用 `SensorSnapshot` / `EcgSample` 接口，B 的 UI 目前用本地 `SensorData` / `sampleSeq`。
2. 远程 A 的接线文档（`FocusLink/WIRING.md`）使用 GPIO17/18、GPIO21/33、GPIO15/16，**没有 TCA9548A/ADS1115**；本地 B 的 `BoardConfig.h` 仍按 TCA9548A/ADS1115 方案。需要确认最终硬件方案；心电直连 ADC2 与 WiFi 的并发也需实测。
3. 远程 C 的 `DataTypes.h`、`Communication.cpp`、`StudyManager.cpp`、`WebPage.h` 是另一套接口（例如 AP `FocusLink-Study`、随机密码、不同的 JSON/控制协议、`ended/rev/restElapsedSec/memo` 等）。本地 B 的 UI 使用了本地 `alertMask`/阈值字段，不能直接套远程 `StudyState`。
4. 远程 `main` 上还没有 B 的 `FocusLink.ino`、`BoardConfig.h`、`DisplayUI.*` 和驱动文件；远程 `FocusLink/` 目前只有 A/C 模块，尚不是完整可编译 Arduino 工程。

## 当前遗留

- 触摸软件手势与屏幕刷新的最终共存仍需上板复核；B 的本地触摸/花屏问题在保存此快照时尚未完成最终联调。
- 需要把 B 的 UI/驱动移植到远程 A/C 接口，或由团队先统一传感器/接线/协议方案后再合并。
- 远程 `main` 的 A/C 代码没有在本分支中覆盖；合并请走单独 PR。
