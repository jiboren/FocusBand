# FocusLink 智学环

**通信方案**　ESP32-S3 创建 Wi-Fi 热点并提供网页。电脑连入热点后，在浏览器打开手环 IP 地址，通过 HTTP 交换 JSON 数据。手环独立计时，网页断开后不影响手环运行，重连时以手环状态为准。

**当前进度**　B 在原版固件上验证了热点、HTTP 首页、`/state` 和板载 IMU。修复清屏越界后的版本已通过电脑测试与编译，尚未烧录。见 [整合版验证记录与三人待办](FocusLink/INTEGRATION.md)。联调请从手环 IP 访问板上网页，本地演练页用于离线测试。

## 三人分工与交付清单

三人共用 [FocusLink/](FocusLink/) 主工程。B 维护唯一的 `setup()` 和 `loop()`。

| 成员 | 负责文件 | 首要任务 |
| --- | --- | --- |
| A · 传感器与信号处理 | `Sensors.h/.cpp` | 实测板载活动和绿板光学，分开核对紫板、红板 |
| B · 板卡、屏幕与集成 | `FocusLink.ino`、`BoardConfig.h`、`DisplayUI.h/.cpp` | 裸主板复测六页显示、触摸、休息与计时 |
| C · 网页、通信与学习管理 | `Communication.h/.cpp`、`StudyManager.h/.cpp`、`WebPage.h`、`DataTypes.h` | 复测[热点与 HTTP 接口 #2](https://github.com/jiboren/FocusBand/issues/2)，与 B 核对断线重连和报告 |

### [B、C 联调验收 #3](https://github.com/jiboren/FocusBand/issues/3)

- [ ] 电脑连接手环热点，浏览器加载板上网页并刷新数据，能区分模拟值、真实值和无效值。
- [ ] 网页操作开始、暂停、继续、休息和结束，手环显示同步变化。手环触摸操作同样更新网页。
- [ ] 断开电脑后手环独立计时。网页提示离线，重连后恢复当前任务和剩余时间。
- [ ] 在 Issue 中记录固件提交号、测试环境、预期与实际结果、失败原因、修复及 AI 参与部分。

## A 的进度与交接

**上板前先看 [Rev3 接线核对单](FocusLink/WIRING.md)**。A 的 [接口定义](FocusLink/Sensors.h)、[采集程序](FocusLink/Sensors.cpp) 和 [B、C 集成示例](FocusLink/SENSORS.md) 已入库。用 `python tools/sensors.py sketch` 生成独立串口自检工程，默认只测绿板。五组电脑测试与 ESP32-S3 交叉编译、链接通过，尚未烧录或实测。

| 工作 | 当前结果 | 下一步 |
| --- | --- | --- |
| [光学模块 #4](https://github.com/jiboren/FocusBand/issues/4) | 双总线驱动、FIFO 与光学算法已写，合成与模拟总线测试通过 | 核实 3.3 V 兼容性、芯片 ID、移开恢复时间和光学基线 |
| [心电与 HRV #5](https://github.com/jiboren/FocusBand/issues/5) | ADC2 单次采样、滤波、R 峰、RMSSD 与波形缓存已写，合成测试通过 | 用心电信号源验证采样连续性，对比 Wi-Fi 关闭和开启工况 |
| [手腕活动 #1](https://github.com/jiboren/FocusBand/issues/1) | 模拟总线测试通过，B 原版实测 `motionValid=true` | A 复核静置和走动统计 |

**共用一块板的顺序**　B 和 C 先用裸主板联调显示、网页与计时，A 再单接绿板。红板先断电检查，后续用 ECG 模拟器做台架测试。

**A 提供的 SensorSnapshot 字段，B、C 可直接引用**

| 数据 | 字段 | 有效位 |
| --- | --- | --- |
| 心电原值、心电心率（bpm）、RMSSD（ms） | `ecg`、`heartRate`、`hrv` | `ecgValid`、`heartRateValid`、`hrvValid` |
| 光学脉率（bpm）、血氧估算（%） | `pulseRate`、`spo2` | `pulseValid`、`spo2Valid` |
| 相对光学读数、腕部活动 | `environment`、`moving` | `environmentValid`、`motionValid` |

`ppgValid` 标记光学信号是否有效，脉率和血氧估算各有独立有效位。无效指标在 JSON 中为 `null`。波形另带序号、时间戳和缺样标志，屏幕与网页各自读取。公开 Issue 只放去标识的测试摘要，记录工况、预期、实际、异常及修复。

## 可独立运行的测试

### 网页演练

直接用 Chrome 打开 [index.html](index.html)。快速演练每轮 20 秒，活动由按钮模拟。日常模式每轮 45 分钟，手动结束休息。切换模式或关闭网页之前请导出记录。

在已安装 Python 和 Chrome 的电脑上，从仓库根目录运行回归测试。

```sh
python -m pip install playwright
python tests/smoke.py
```

本次测试通过了 320、390、820 像素宽度检查、提醒与推迟、模拟活动确认、任务备注恢复、日常手动休息和两种模式的导出。测试加速了网页计时，未测试硬件。

### 六轴活动采样

[MotionCheck.ino](examples/MotionCheck/MotionCheck.ino) 仅用于 QMI8658 串口测试，独立于主工程。目标板为 Waveshare ESP32-S3-Touch-LCD-1.28 Rev3，示例按 Arduino ESP32 2.0.12、ESP32S3 Dev Module 编写。编译和实物测试待完成。

串口波特率 115200。每秒输出一次，`M,0` 表示低活动，`M,1` 表示活动，`M,?` 表示未知。阈值需要实测，腕部活动不能直接证明起身或行走。
