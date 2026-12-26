# FocusLink · A 端软件交接

基于 [主分支 0c254e0](https://github.com/jiboren/FocusBand/tree/0c254e09be46cbf8122e145896d60ce1d56faa8f)，包含 B 的圆屏与 C 的通信、计时接口。**本次交付完成软件验证，未烧录。** [B 原版上板记录](B-VERIFY-20261226.md)只对应原版。绿板、紫板和心电台架的实测结果均留空。

## 现在如何使用

- **A** 负责采集、信号处理、有效位、错误统计和离线报告。无需连接开发板就能运行下方电脑检查。
- **B** 保留现有板上程序即可继续联调。采用此版时从同一份完整工程打开 `FocusLink/FocusLink.ino`。不要把独立的 `SensorCheck.ino` 放进主工程。
- **C** 继续用 `/state` 和 `/ecg`。计时、轮次、控制及导出沿用原协议。新版网页单独交付时只替换 `FocusLink/WebPage.h`，不需要覆盖其他固件源码。
- **现场** 暂不接红、绿、紫板、电池和电极。红板 SDN 旁的电阻与焊点仍待核对，心电台架只使用模拟信号源。要恢复外设接线时先看[接线核对单](WIRING.md)。

### 生成不访问外接模块的整合工程

共享工程的默认开关不变。若 B 希望完全停止探测绿板，可在项目根目录执行以下命令。脚本会打印新建的 `.ino` 路径，不修改原工程，不连接串口，不烧录。

```sh
python tools/sensors.py bare --output ./local
```

| 工程 | 圆屏、触摸、热点和计时 | 板载 IMU | 绿板 | 紫板 | 心电 |
| --- | --- | --- | --- | --- | --- |
| 共享主工程 | 开 | 开 | 开，未接时离线 | 关 | 关 |
| `bare` 生成的副本 | 开 | 开 | 关 | 关 | 关 |

主板上的 20 秒专注和 10 秒休息只影响演示时长。接不到信号时，指标保持无效。离线网页的模拟数据不会进入固件。

## B、C 读取哪些数据

每次用一份 `getSensorSnapshot()` 快照。无效数据在 `/state` 中为 `null`，显示横线，不计入均值。能读到传感器不代表所有指标都可用。

| 任务 | 正常数据 | 使用条件 |
| --- | --- | --- |
| [#1 板载活动](https://github.com/jiboren/FocusBand/issues/1) | `moving` | `motionValid`。腕部运动不能证明已经起身 |
| [#4 绿板](https://github.com/jiboren/FocusBand/issues/4) | `pulseRate`、`spo2` | 分别使用 `pulseValid`、`spo2Valid`。PR 与 ECG 心率分开，血氧仅作未标定的教学估算 |
| [#4 紫板](https://github.com/jiboren/FocusBand/issues/4) | `environment`、`environmentAlert` | `environmentValid`。单位为相对光学变化百分比，不代表颗粒物浓度 |
| [#5 心电](https://github.com/jiboren/FocusBand/issues/5) | `ecg`、`heartRate`、`hrv` | 分别使用 `ecgValid`、`heartRateValid`、`hrvValid`。HRV 为 RMSSD，单位 ms |

波形读取沿用 `GET /ecg?after=序号`。每个读者保存自己的游标，设备重启后归零。遇到缺样标志或空值就断开曲线。缺少一个 4 ms 采样周期会打断连续窗口，重新形成足够的有效 RR 后才输出 RMSSD。

## 新增只读诊断

**仅运行 A 更新版的主板提供 `GET /sensors`**。使用串口显示的热点地址和这个路径。B 已验证的旧版若返回 404，可以继续使用 `/state`。诊断独立于控制接口，不改变学习状态，不回传任务、备注、原始波形、脉率或网络密码。

- `boot` 改变表示设备重新启动或切换，计数不可跨启动相减。`timestampMs` 是读取快照时的开机毫秒数。
- 四组数据分别为 `motion`、`ppg`、`environment`、`ecg`。各组都有 `status`。外设启动失败时，其他能启动的采集仍继续。
- `motion.samples`、`activeSamples` 为最近完整一秒的样本数和活动点数。`stillWindows`、`movingWindows`、`unknownWindows` 分别累计静止、活动、样本不足的已完成窗口。断线期间没有完整窗口，不补作静止。活动总线故障另计入 `errors`。
- 两路光学的 `id` 为十进制寄存器读数，0 表示未取得有效标识。17 对应 0x11，21 对应 0x15。后者不能单独区分 MAX30102 和 MAX30105。光学 `samples` 和 `errors` 分别统计帧与驱动故障。
- `ecg.samples` 统计所有 ADC 成功读取。`leadOffSamples` 和 `clippedSamples` 是其中不重叠的两类不可用读数，优先计脱落。`errors` 统计 ADC 读取失败，`lastError` 保留最近非零驱动错误码，恢复后不清零。`missed` 依据时间间隔估算，`maxIntervalMs` 是开机以来最大间隔。

| status | 含义 |
| --- | --- |
| `disabled` / `waiting` | 功能关闭 / 等待首批数据或首个窗口 |
| `init_error` / `offline` / `id_mismatch` | 初始化失败 / 未收到新数据或通信异常 / 标识与所选驱动不符 |
| `sparse` | IMU 一秒内不足 15 点 |
| `no_contact` / `no_pulse` / `no_baseline` | 光学信号未满足接触阈值 / 尚无合格脉率 / 尚无有效光学基线 |
| `stale` / `adc_error` / `leads_off` / `clipped` / `no_rr` | 心电超时 / 读取失败 / 导联脱落 / 削顶 / 尚无合格的 RR 间隔 |
| `ready` | 已有该模块的基本有效结果，其他指标仍分别检查有效位 |

## 可复现的软件检查

在项目根目录运行。生成工程和整理日志只需 Python 3.9+，本机测试另需支持 C++17 的 g++ 或 clang++。

```sh
python tools/sensors.py test
```

本轮电脑检查通过 8 组 C++ 和 7 项 Python 测试。使用合成输入、模拟总线和虚拟时钟，覆盖启动失败隔离、缺样、计数回绕、断流恢复、双游标读取、诊断 JSON 和日志汇总。合成 800/840 ms 交替 RR 的 RMSSD 为 40.00 ms，该值仅用于算法检查。

Arduino-ESP32 2.0.12 和 2.0.17 各编译、链接四种配置，包含默认、仅板载、全部传感器、关闭热点并开启心电的对照配置。未用这些构建操作主板。

### 后续按需使用

独立工程的 `--profile` 可选 `motion`、`green`、`purple`、`ecg`。每次生成一份只开一个模块的工程。烧录独立程序会替换圆屏固件，由 B 统一安排。

```sh
python tools/sensors.py sketch --profile motion --output ./local
```

如后续已有串口日志，可以单独汇总活动或心电。不要求凑齐所有文件。输入只在本机读取，输出文件已存在时停止。

```sh
python tools/sensor_report.py --still still.txt --moving moving.txt --output motion.md
python tools/sensor_report.py --wifi-off off.txt --wifi-on on.txt --web web.txt --output ecg.md
```

- 活动日志支持 `MotionCheck` 的 `M,0`、`M,1`、`M,?` 和独立自检的 `motion=`。静置和活动各 30 秒。只数实际收到的报告。
- 心电使用主工程的 `[ECG]` 行。每种工况单独保存同一次启动中相隔约 60 秒的完整记录。脚本核对 Wi-Fi 配置、时间与计数，无法从配置推断是否真的有网页访问。旧日志缺少的诊断项保留空缺。
- 不上传完整串口日志、热点密码、个体波形和个人信息。公开交接只放去标识的统计结果，并注明来源。当前外设实测和三种 Wi-Fi 工况均未完成。

本次 A 端实现、电脑检查和交接文档由 Codex 辅助完成。
