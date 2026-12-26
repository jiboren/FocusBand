# FocusLink ABC 联调候选版（2026-12-26）

## 当前基线

- 本地基线为此前 FocusLink-ABC-Windows 联调版（0ccb551），保留 C 的网页、6 个计时状态、轮次/版本校验、离线报告、Windows 防干扰联动。
- B 的圆屏、触摸驱动、绘图代码取自团队仓库 main 的 B-work 快照（340ff65fd01195765c1a1d66d4e67dfe37d8b4c7）。此快照本身尚未合入 A/C。
- A 的 Sensors.cpp、Sensors.h、Ecg.h、EcgHistory.h、MaxBus.h、MaxFifo.h、Motion.h、Optical.h 与该远端 main 对应文件字节相同。保留 A 的直连方案，不采用 B 旧的 TCA9548A/ADS1115 方案。
- 本包是独立本地候选，不是 GitHub main；旧项目、团队仓库及板上固件均未修改。不得直接覆盖 main。

## 本轮主要修复

1. B 的圆屏移植到 A 的 SensorSnapshot / EcgSample 与 C 的 StudyState，不使用 B 的模拟 sensorData 或旧 alertMask；保持 C 的统一计时状态与控制接口。
2. HR 仅指 ECG 心率；PR 为光学脉率；SpO2、HRV 各自按有效位显示。环境显示为相对光学变化百分比，非空气污染浓度。心电使用独立游标，遇到缺失点断开，不编造数据。
3. 保留 B 的内部 RAM 帧缓冲、数字表盘、六页、触摸坐标手势、文字颜色修复和先启动 Wi-Fi 再启动 UI 的设置。屏幕初始化失败不再死循环，串口报告错误并继续尝试计时/网页。
4. **重点给 B：GUI_Paint.cpp 的 Paint_Clear 在 Scale=65 时 Paint.WidthByte 已经是 WidthMemory*2，原循环仍遍历 WidthByte 并把 X 再乘 2，导致 240×240 的 RGB565 内存被写出边界（最后一行超出 480 字节）。改为 X < Paint.WidthMemory，且 Paint_SetPixel 两级坐标边界都使用 >=。** 电脑测试在原始代码上复现哨兵被修改，修复后通过；这可能与黑屏/heap 异常有关，但不是已证实的唯一真机根因。

## 软件验证（本轮）

- MSVC 编译真实 B DisplayUI.cpp、GUI_Paint.cpp、五个字体；以桩模拟硬件。对六页实际绘制、缓冲前后 512 个像素哨兵、边界坐标、无效读数、独立光学脉率、结束状态、ECG 断点、环境采样去重和触摸手势测试均通过。
- MSVC 编译真实 StudyManager.cpp 和同步通信测试，计时、冲突、millis 回绕、20 批共 3750 个模拟心电点等通过。
- HTML 独立页和固件内嵌页各通过 57 项断言；Windows 客户端 71 项断言通过，均为模拟数据。
- ESP32 工具链目前仍无法启动（xtensa-esp32s3-elf-g++.exe --version 报 Illegal System DLL Relocation）。因此没有完成 ESP32 交叉编译、板上渲染、Wi-Fi/屏幕/触摸共存验证；没有生成或烧录任何新固件。
- 本机当前未枚举到串口。本包不含可烧录 bin 文件；FocusGuard.exe 仍是上一版验证过的 Windows 程序。

## B 复核（2026-12-26）

- 使用 Arduino-ESP32 **2.0.12** 和 **2.0.17** 均交叉编译通过（2.0.12：822341 bytes / 64012 RAM；2.0.17：834557 bytes / 64232 RAM）。
- 2.0.12 固件已烧录 COM6：AP、触摸、显示、A 传感器开关日志正常；`GET /` 200（34604 bytes），`GET /state` 200。
- B 已确认屏幕与触摸正常；电脑网络测试后已恢复。
- ECG/环境开关仍为 0；绿板/紫板未接；A 的 ADC2 直连 + WiFi 60 秒对照测试仍待完成。

## B 接手与上板顺序

1. 在新目录解压，不覆盖任何工程。优先使用 B 已能编译的 ESP32-S3 / Arduino-ESP32 2.0.17 环境，按照原板卡设置编译 FocusLink/FocusLink.ino（本文未验证这些设置）。
2. 暂时只使用裸板，不接人体电极。保持本包默认 ECG/ENV 关闭；由 A/B 确认最终接线。不要混用 B 的旧 TCA/ADS1115 引脚。
3. 编译成功后由负责人确认备份和烧录。串口观察 AP、[UI] largest internal free block、[UI] display ready 或失败日志。先确认屏幕、触摸和 Wi-Fi 热点。
4. 同时打开设备网页和 FocusGuard，保持电脑联动默认关闭，检查手环与网页的模式、轮次、累计专注时间，执行开始、暂停、继续、休息、结束。
5. 在准备好的安全演示环境显式启用 Windows 联动，检查休息、Esc、掉线解除保护。再按 A 的 WIRING.md 逐项验证传感器。
6. 若初次 AP 初始化失败，后续重试 Wi-Fi 与 UI 任务可能仍有 B 记录的竞争风险；观察串口与真机，不把此版认定为最终稳定固件。

## 电脑快速演示

不接手环：双击 FocusLink-Demo.html；这是明确标注的本地模拟页。Windows 客户端也可通过 desktop/verify.cmd 测试，真实联动必须连接手环。不要把模拟数据冒充现场采样。

## 文件归属

C 的 Communication、StudyManager、DataTypes、WebPage 和 desktop 未改变；A 的驱动未改变。本轮集成变更集中在 B 的 DisplayUI、CST816S、DEV_Config、GUI_Paint、FocusLink.ino（含接口适配和边界修复）。B 核查后再协同提交 PR，建议保留远端 SensorCheck、examples、tools 等其他成果。