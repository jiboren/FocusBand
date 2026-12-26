# FocusLink 智学环 · FocusBand 原型

**A 负责传感器与信号处理，B 负责开发板、屏幕与集成，C 负责网页、通信和学习管理。** 当前仓库包含网页版与 BLE 活动检测原型，三人方案中的 WiFi 热点、外接传感器和手环界面还未在此版本实现。

## A 的进度与交接

| 工作 | 当前结果 | 下一步 |
| --- | --- | --- |
| [光学模块 #4](https://github.com/jiboren/FocusBand/issues/4) | 待确认 MAX30100 / MAX30102 实物型号和 MAX30105 模块规格 | A 与 B 确认总线分配，分路读原始值，验证移开与恢复 |
| [心电与 HRV #5](https://github.com/jiboren/FocusBand/issues/5) | AD8232 采集、滤波、R 峰和 RMSSD 尚未实现 | A 先用合成波形做测试，拿到板后再测采样连续性 |
| [手腕活动 #1](https://github.com/jiboren/FocusBand/issues/1) | 已写 QMI8658 采样、活动判断和 BLE 上报，网页模拟通过 | B 先编译烧录，A 复核静置和走动统计 |

**共用一块板的顺序**　B 验证烧录和屏幕 → A 测光学模块 → C 测热点通信 → A 测心电采样 → B 集成。等待期间，B、C 可使用明确标注的模拟数据。

**拟交接给 B、C 的字段，待三方确认**

| 数据 | 字段 | 有效位 |
| --- | --- | --- |
| 心电原值、心电心率（bpm）、RMSSD（ms） | `ecg`、`heartRate`、`hrv` | `ecgValid`、`heartRateValid`、`hrvValid` |
| 光学脉率（bpm）、血氧估算（%） | `pulseRate`、`spo2` | `ppgValid`、`spo2Valid` |
| 相对光学读数、腕部活动 | `environment`、`moving` | `environmentValid`、`motionValid` |

建议无效数据在 JSON 中发 `null`，页面显示“—”。波形另带序号、时间戳和缺样标志，屏幕与网页各自读取。以上字段尚未接入当前 BLE 协议。公开 Issue 只放去标识的测试摘要，记录工况、预期、实际、异常及修复。

## 当前可运行的原型

记录学习进度，在休息结束后提示从哪里继续。网页可以独立演练，也可以连接 ESP32-S3 腕带获取手腕活动数据。

**2026-12-26 交接状态**　网页版和模拟蓝牙测试通过。固件已有源码，编译、烧录和真实蓝牙连接尚未验证。腕部活动不能直接证明起身或行走。

## 从这里接手

在对应 Issue 下留言认领，写明预计完成时间。硬件和前端可同时开始。提交 PR 时关联 Issue，附上测试环境、实际结果和未解决的问题。没有写入权限的队友可以 Fork 后提 PR。

| 任务 | 当前状态 | 验收结果应包含 |
| --- | --- | --- |
| [#1 硬件编译与传感器采样](https://github.com/jiboren/FocusBand/issues/1) | B 烧录，A 验证 | 编译结果、串口日志、静置和走动各 30 秒的统计 |
| [#2 前端异常数据测试](https://github.com/jiboren/FocusBand/issues/2) | C 负责 | 未知数据、超时、断开和重连的自动化测试 |
| [#3 真机联调](https://github.com/jiboren/FocusBand/issues/3) | B、C 等待 #1 烧录 | 串口指令、任务恢复提示和导出记录相互吻合 |

## 本地运行

安装 Python 3 和 Chrome 后执行以下命令。

```sh
git clone https://github.com/jiboren/FocusBand.git
cd FocusBand
python -m http.server 8000 --bind 127.0.0.1
```

用 Chrome 打开 [本地工作台](http://localhost:8000/)。选择「快速演练」并开始任务，约 20 秒后进入提醒。开始休息，模拟活动持续 5 秒后确认，检查是否显示上次留下的进度备注。结束后导出记录。

真机测试请选择「日常计时 / 蓝牙」，在 Windows Chrome 中连接 FocusBand。默认专注 45 分钟，连续活动 30 秒后需本人确认。缺失的传感器数据不应计为静止。

## 工作记录与测试结果

| 2026-12-26 检查项 | 结果 | 证据与范围 |
| --- | --- | --- |
| [网页](index.html) | 通过 | 快速演练、推迟后再次提醒、活动确认、恢复备注、导出记录。日常模式无设备时可手动休息，不计入活动达标次数 |
| 页面宽度 | 通过 | Chrome 在 320、390、820 像素视口下均无横向溢出 |
| [模拟蓝牙](tests/smoke.py) | 通过 | 注入静止和活动通知，捕获指令 F → A → B → F，断开后显示无活动数据。测试加速了计时 |
| [腕带固件](BandLink/BandLink.ino) | 待验证 | 已实现传感器读取、BLE 通知和指令串口输出。当前环境缺少编译工具链，未做实物测试。暂无屏幕或振动反馈 |

在仓库根目录复测。此次使用 Python 3.13、Playwright 1.64.0 和本机 Chrome。

```sh
python -m pip install playwright
python tests/smoke.py
```

成功时依次输出 `local passed` 和 `BLE mock passed; OK`。测试使用模拟设备，不需要启动本地服务器。

## 固件与通信约定

目标板为 Waveshare ESP32-S3-Touch-LCD-1.28 Rev3。使用 Arduino ESP32 2.0.12，选择 ESP32S3 Dev Module，打开 [BandLink.ino](BandLink/BandLink.ino)。QMI8658 使用 SDA 6、SCL 7，串口波特率 115200。

| BLE 项目 | UUID | 用途 |
| --- | --- | --- |
| 服务 | `a53a0001-1724-4d9a-9a66-5045fb100002` | 设备名 FocusBand |
| 通知 | `a53a0002-1724-4d9a-9a66-5045fb100002` | 每秒上报一次，`M,0` 低活动、`M,1` 活动、`M,?` 未知 |
| 写入 | `a53a0003-1724-4d9a-9a66-5045fb100002` | `F` 专注或恢复、`A` 提醒、`B` 休息、`I` 空闲 |

固件约每秒采样 25 次，有效样本少于 15 个时报告未知。动态加速度超过 0.10 g 的样本占比达到 20% 时报告活动。这些是初始阈值，后续根据 #1 实测结果调整。
