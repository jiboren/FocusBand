# FocusLink 智学环

**通信方案**　ESP32-S3 创建 Wi-Fi 热点并提供网页。电脑连入热点后，在浏览器打开手环 IP 地址，通过 HTTP 交换 JSON 数据。手环独立计时，网页断开后不影响手环运行，重连时以手环状态为准。

**当前进度**　已验证本地网页的演练和计时。热点、HTTP 接口、真实传感器联调和触摸屏双向同步仍待开发验证。仓库中的本地网页不能直接连接手环。

## 三人分工与交付清单

下表是计划中的 `FocusLink/` 工程结构。B 维护唯一的 `setup()` 和 `loop()`，各模块独立测试后再合并。

| 成员 | 负责文件 | 首要任务 |
| --- | --- | --- |
| A · 传感器与信号处理 | `Sensors.h/.cpp` | 实现 `initSensors()`、`updateSensors()`，输出数据及有效位 |
| B · 板卡、屏幕与集成 | `FocusLink.ino`、`BoardConfig.h`、`DisplayUI.h/.cpp` | 确认烧录、屏幕、触摸和引脚，集成 A、C 的模块 |
| C · 网页、通信与学习管理 | `Communication.h/.cpp`、`StudyManager.h/.cpp`、`WebPage.h`、`DataTypes.h` | 先与 A、B 确认共享字段，再实现[热点与 HTTP 接口 #2](https://github.com/jiboren/FocusBand/issues/2) |

### [B、C 联调验收 #3](https://github.com/jiboren/FocusBand/issues/3)

- [ ] 电脑连接手环热点，浏览器加载板上网页并刷新数据，能区分模拟值、真实值和无效值。
- [ ] 网页操作开始、暂停、继续、休息和结束，手环显示同步变化。手环触摸操作同样更新网页。
- [ ] 断开电脑后手环独立计时。网页提示离线，重连后恢复当前任务和剩余时间。
- [ ] 在 Issue 中记录固件提交号、测试环境、预期与实际结果、失败原因、修复及 AI 参与部分。

## A 的进度与交接

| 工作 | 当前结果 | 下一步 |
| --- | --- | --- |
| [光学模块 #4](https://github.com/jiboren/FocusBand/issues/4) | 待确认 MAX30100 / MAX30102 实物型号和 MAX30105 模块规格 | A 与 B 确认总线分配，分路读原始值，验证移开与恢复 |
| [心电与 HRV #5](https://github.com/jiboren/FocusBand/issues/5) | 主分支尚无完整心电采集与验证结果 | A 先用合成波形做测试，拿到板后再测采样连续性 |
| [手腕活动 #1](https://github.com/jiboren/FocusBand/issues/1) | 已保留 QMI8658 串口测试示例，未上板验证 | B 先编译烧录，A 复核静置和走动统计 |

**共用一块板的顺序**　B 验证烧录和屏幕 → A 测光学模块 → C 测热点通信 → A 测心电采样 → B 集成。等待期间，B、C 可使用明确标注的模拟数据。

**拟交接给 B、C 的字段，待三方确认**

| 数据 | 字段 | 有效位 |
| --- | --- | --- |
| 心电原值、心电心率（bpm）、RMSSD（ms） | `ecg`、`heartRate`、`hrv` | `ecgValid`、`heartRateValid`、`hrvValid` |
| 光学脉率（bpm）、血氧估算（%） | `pulseRate`、`spo2` | `ppgValid`、`spo2Valid` |
| 相对光学读数、腕部活动 | `environment`、`moving` | `environmentValid`、`motionValid` |

建议无效数据在 JSON 中发 `null`，页面显示“—”。波形另带序号、时间戳和缺样标志，屏幕与网页各自读取。这些字段尚待 C 写入共享结构和 HTTP 接口。公开 Issue 只放去标识的测试摘要，记录工况、预期、实际、异常及修复。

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
