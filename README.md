# FocusLink ABC 联调候选版 · 2026-12-26

**[A 端软件交接](A_HANDOFF.md)**　新增只读诊断、板载 IMU 独立运行配置和离线日志汇总。A 更新版已完成电脑检查与编译，尚未烧录。下方 B 的实机记录对应原版。

**最新变更与真机待验项：[B 新版圆屏集成说明](B-INTEGRATION-20261226.md)**。B 已完成 2.0.12/2.0.17 编译、2.0.12 上板、屏幕/触摸和 HTTP 验证，记录见 [B 验证记录](B-VERIFY-20261226.md)。ECG/环境和 ADC2+WiFi 对照仍待 A 实测。

- **Windows**　运行根目录的 FocusGuard.exe。首次连接只查看状态。详见 [桌面端说明](desktop/使用说明.md)。
- **不接硬件**　双击 FocusLink-Demo.html 体验模拟流程，或双击 desktop/verify.cmd 运行离线检查。离线网页与桌面演练互相独立。
- **团队开发**　先读 [联调与验收](INTEGRATION.md)。本包作为 PR #8 提交；2.0.12 已烧录验证。不要用旧固件或旧接线覆盖当前版本。

## 原 ABC 接线与验证说明

这个独立工程保留 B 的圆屏、触摸和 C 的 Wi‑Fi 热点、网页、计时与报告，使用 [A 的真实采集驱动 040809a](https://github.com/jiboren/FocusBand/tree/040809a2105315160c8b8a6f0662a0c6ff02ec5d/FocusLink)。只解压到新目录。原来的 B+C 工程仍可用于不接外设的模拟演示。本包没有预编译固件。

## 如何选

| 需要验证的内容 | 选用版本 | 观察结果 |
| --- | --- | --- |
| C 的网页与 B 的触摸能否双向操作 | 原 B+C，或本包裸板 | 网页开始，圆屏暂停，网页继续，断线后计时仍在运行 |
| 现有模块能否采集 | 本包默认配置 | 接绿板验证脉率，静置和移动手腕验证板载 IMU，缺信号显示横线 |
| 热点与心电能否同时工作 | 本包打开 ECG 做对照 | 比较相同输入、相同时长下的成功样本、错误、漏采和波形 |
| 开热点后反复漏采且无法达标 | 另评估外接 ADC | 需要加硬件、接线并开发驱动。原 B+C 只预留了相关宏 |

## 接线与启动

按 [Rev3 接线核对单](WIRING.md) 确认主板版本、电源、电平与线序。不要用线色单独判断，不带电改线。先只接绿板。**仅用 ECG 信号源做心电联调，不贴人体电极**。参考 [ADI 评估板安全说明，第 1 页](https://www.analog.com/media/en/technical-documentation/user-guides/ad8232-evalz_ug-514.pdf)。

| 功能 | GPIO | BoardConfig.h 默认值 |
| --- | --- | --- |
| 触摸、板载 QMI8658 共用 Wire | SDA 6，SCL 7 | 触摸开启，FOCUSLINK_ENABLE_IMU 为 1 |
| 绿板 PPG，Wire1 | SDA 17，SCL 18 | FOCUSLINK_ENABLE_PPG 为 1 |
| 红板 AD8232 | OUTPUT 15，LO+ 16，仅监控一侧导联 | FOCUSLINK_ENABLE_ECG 为 0 |
| 紫板 MAX30105，独立软件 I²C | SDA 21，SCL 33 | FOCUSLINK_ENABLE_ENV 为 0 |

两块光学模块同为 0x57，不能并到同一对信号线。原 B+C 的 GPIO15/16 留给外接总线，本包改为心电专用。若已按旧方案接外设，先断电拆除对应连接。固定引脚在 Sensors.cpp 和 MaxBus.h 内。不要把两套 BoardConfig.h 混用。

1. 打开 `FocusLink/FocusLink.ino`。原工程建议以 Arduino-ESP32 2.0.12、ESP32S3 Dev Module、QIO Flash、QSPI PSRAM、USB CDC On Boot 关闭为基准。核实实板再选配置。新版 B 屏幕帧缓冲改用内部 RAM；板卡设置由 B 核实。由 B 统一负责烧录。切勿使用旧固件替代本版本。
2. 串口 115200，复位看 `FocusLink-Study` 的随机密码和 IP。连入后浏览器打开串口给出的 HTTP 地址。勿公开密码。网页和手环共用计时状态，重启会清空。离线打开 `FocusLink-Demo.html` 仅演练模拟数据。
3. 先查 `/state`。固件固定 `demo=false`，指使用驱动接口。接通与否看 `ppgOnline`、`ppgSamples`、`ppgErrors`、`motionValid` 和各指标有效位。仅开启功能不表示拿到了有效读数。指腹轻盖光窗后观察 PR，移开后检查读数失效。HR 是心电心率，PR 是光学脉率。光学变化为相对基线的百分比，不表示颗粒物浓度。
4. 主程序保持 20 秒专注和 10 秒休息的快捷计时。需要恢复常规时长时在 DataTypes.h 将 `FOCUSLINK_DEMO_MODE` 改为 0。当前三色提醒取决于时间和忽略次数，未进行生理疲劳分级。

## 用 60 秒对照试验决定是否增加硬件

使用同一个心电信号源和相同的传感器开关。把 BoardConfig.h 中的 `FOCUSLINK_ENABLE_ECG` 改为 1。第一次将 `FOCUSLINK_ENABLE_WIFI` 设为 0，第二次改回 1 并持续打开网页。两次均等启动稳定后记录相隔约 60 秒的两行 `[ECG]` 串口数据。

| 工况 | 时间差 t（ms） | samples 增量 | errors 增量 | missed 增量 | maxDt（ms，开机以来最大值） | 波形与信号源是否一致 |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| 关热点 | | | | | | |
| 开热点，网页刷新 | | | | | | |

目标 250 Hz，60 秒理论约 15,000 次。samples 只代表 ADC 成功读取次数。核对导联、输入饱和、波形断点和信号源给定的节律。若开热点后持续出错、掉点或节律不一致，暂时分开演示，不填假数据。参考[乐鑫 ESP32-S3 ADC 使用限制](https://docs.espressif.com/projects/esp-idf/en/v4.4.4/esp32s3/api-reference/peripherals/adc.html)。是否增加外置 ADC 由实测决定。两块光学模块已分总线，不必为外置 ADC 一并购入多路开关。

## 电脑复测

在本目录运行。tests 里的桩只用于电脑测试，不得复制入手环工程。测试以合成输入验证接口，无法替代触摸、网络和传感器真机测试。

```text
node tests/web.cjs
g++ -std=c++17 -Itests tests/check.cpp FocusLink/StudyManager.cpp -o check.exe
python -c "import subprocess; open('check.log','wb').write(subprocess.check_output(['./check.exe']))"
python tests/verify.py check.log
```

屏幕与网页各自读取同一份心电缓存。网页单次请求最多取 4 批、每批 64 点。断点处不补画。电脑测试覆盖计时、重连、脉率与心率区分、无效值、缓存溢出及连续 20 次模拟网页轮询。AI 协助完成接口适配和测试。
