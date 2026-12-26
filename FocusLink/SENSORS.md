# A 的传感器联调指南

独立模块面向 Waveshare ESP32-S3-Touch-LCD-1.28 Rev3 和 Arduino ESP32 **2.0.12**。先读[接线与安全核对单](WIRING.md)。开发板只有一块，B 保留可用的屏幕工程，A 用独立工程逐项测。C 可以先对接快照字段，无需等待实物。

## 先跑绿板

在仓库根目录执行，Python 3.9+ 即可生成完整工程，不自动安装工具或烧录。

```sh
python tools/sensors.py sketch
```

1. 打开命令输出路径下的 **SensorCheck.ino**。生成器每次新建一个目录，将测试入口及所需头文件和源文件放在一起。仓库内的 [SensorCheck.ino](../SensorCheck/SensorCheck.ino) 是模板。修改正式代码请回到仓库，拉取更新后重新生成。
2. Arduino IDE 选择 ESP32S3 Dev Module 与实际串口，使用板载 USB 转串口时关闭 USB CDC On Boot。只使用核心自带的 Wire 和 IDF 驱动。先验证编译。烧录会替换当前演示程序，和 B 约好用板时段。
3. 核对线序、模块电压与 I²C 上拉后断电插好绿板。自检默认只有 GREEN 为 true。只接 USB，烧录后以 **115200** 打开串口监视器。此过程不要接人体电极。
4. 观察 `GREEN id`、`online`、`n`、`err`、`red`、`ir`。稳定后应每秒约增 100 帧。先空置，再用指腹轻盖光窗并保持静止 5 至 10 秒，移开后再放回。记录有效值出现与消失所需的时间。质量不足时显示 `--`。

| 现象 | 优先排查 |
| --- | --- |
| `id=0x00 online=0`，错误计数增加 | 断电检查共地、供电、虚焊与 SDA/SCL 是否交叉，核实上拉电平 |
| 绿板 `id=0x11` | 按 [MAX30100](https://www.analog.com/media/en/technical-documentation/data-sheets/max30100.pdf) 的 16 位、红外在前格式读取 |
| `id=0x15` | [MAX30102](https://www.analog.com/media/en/technical-documentation/data-sheets/max30102.pdf) 与 [MAX30105](https://www.analog.com/media/en/technical-documentation/data-sheets/max30105.pdf) 可能相同。固件根据所接总线分配用途，不能仅凭 ID 确定型号 |
| 在线但没出脉率 | 先检查红光和红外原始值是否随遮挡变化。排查松动、强光、饱和、手指移动，记录原始幅度后再调接触阈值 |
| 有脉率但血氧为空 | 独立有效位。未标定的比值估计未通过质量检查，不能补常数 |

## B 集成

保留 `FocusLink/` 中 A 的全部 .h 文件和 `Sensors.cpp`。在 B 的主程序中加入以下调用。**不要合并测试用 .ino**。无需额外定义全局变量或启动第二个串口监视器。

```cpp
#include <Wire.h>
#include "Sensors.h"

// B 的 setup() 内，若屏幕已启动 Wire 就跳过 Wire.begin。
Wire.begin(6, 7, 400000);
SensorOptions opt;
opt.ppg = true;           // Wire1 SDA17 / SCL18
opt.motion = true;        // 使用 B 已初始化的 Wire，勿另开驱动配置 IMU
opt.environment = false;  // 紫板单测通过后改 true，软件 SDA21 / SCL33
opt.ecg = false;          // 先用模拟器验证 GPIO15、LO+ GPIO16
if (!initSensors(opt)) Serial.println("sensor init failed");

// B 的 loop() 内，频繁调用，不要被界面或网络长时间阻塞
updateSensors();
const SensorSnapshot sensors = getSensorSnapshot();
```

无参 `initSensors()` 只开绿板。两种初始化方式选其一，开机仅调用一次。带参数版返回值表示驱动和采集任务是否启动，外设是否就绪仍需看快照。若初始化失败先检查资源，修复后重新启动。后台任务分别采集 ECG 和光学数据。触摸与 IMU 共用主循环的 Wire，避免在其他线程并发访问。建议每 10 ms 内至少调用一次 `updateSensors()`，按需降频刷屏。

## C 读取和传输

在 `DataTypes.h` 引用 [Sensors.h](Sensors.h)，例如在系统状态中放一个 `SensorSnapshot sensors;`。一次刷新用同一个快照。有效位为假时 JSON 写 `null`，界面用横线占位，不计入健康提醒、平均值和低活动时间。手指接触、模块在线和指标可用是三个不同状态。

| 字段 | 取值与有效位 |
| --- | --- |
| `ecg`, `ecgFiltered`, `rrMs` | ADC 原值、滤波计数和相邻峰间隔 ms。诊断看 `adcOk` 与 `leadsOff`，有效心搏看 `ecgValid` |
| `heartRate`, `hrv` | ECG 心率 bpm、RMSSD ms，分别看 `heartRateValid`、`hrvValid`。不要把光学脉率写进 ECG 心率 |
| `pulseRate`, `spo2` | 光学脉率 bpm 与估算血氧 %，分别看 `pulseValid`、`spo2Valid`。当前 `ppgValid` 与 `pulseValid` 同步 |
| `environment`, `environmentAlert` | 相对光学变化 % 与变化提醒，两者都需要 `environmentValid` |
| `moving` | 仅在 `motionValid` 为真时判别腕部活动 |
| `timestampMs`, `ecgMs`, `ppgMs`, `environmentMs` | 开机后的快照与采集时间，毫秒。各模块离线时旧时间不得当作新样本 |

波形缓冲 512 点，250 Hz 下约 2 秒。屏幕、网页分别维护独立游标，多客户端也各用一个。HTTP 可用 `GET /ecg?after=上次序号`，返回本批样本与新的游标。首次从 0 开始，设备重启后重置游标。没有新数据时返回空数组。

```cpp
// 屏幕持久保存 cursor。HTTP 由请求提供 cursor，响应带回更新的值。
static uint32_t cursor = 0;
EcgSample points[64];
const size_t n = readEcgSamples(cursor, points, 64);
// points[i] 包含 sequence, timestampMs, raw, filtered, valid, gap
// gap 为真时断开与上一点的连线。valid 为假时该点留空。
```

一次最多 64 点，建议每 100 至 200 ms 取一次，积压时分批补读。覆盖旧数据时返回最早可用点并标缺口。设备端不保存个人身份，也不自动向网络发送生理数据。

## 上板验收与限制

- **绿板**按 100 Hz 取样，每 4 点平均，约 4 秒窗口检查红光和红外相关性及周期性。血氧用两路去趋势后的相对均方根之比 R 做教学估算，公式为 110 − 25R。没有针对实物标定，不能用于诊断或治疗。
- **紫板**单测设 GREEN=false、PURPLE=true。50 Hz 单红光启动后保持背景稳定至少 2 秒。每 200 ms 计算相对基线变化，连续 3 次超出相对和绝对门槛才提示。用纸片靠近、移开测响应，勿用烟火。只能证明光学变化，**尚不能证明题目要求的颗粒物测量已通过**。需另做光路、参考样本和标定。
- **红板**单测时 ECG=true、GREEN=false，使用信号源。LO+ 缺省启用，单路有漏检风险。要测两路，先断开紫板，接 LO− 并设 LO_MINUS=true。PLOT_ECG=true 时串口绘图器输出滤波值，Gap 标出断点。PLOT_ECG=false 时每秒报告计数和指标。[ESP32-S3 ADC2](https://docs.espressif.com/projects/esp-idf/en/v4.4.4/esp32s3/api-reference/peripherals/adc.html) 目标每 4 ms 读一次，驱动报错、长间隔、脱落、削顶都使连续窗口失效。关 Wi-Fi、开热点和网页轮询分别测 60 秒，记录 n 增量（目标约 15000）、err、missed 和最大间隔 maxDt。采样中断必须报告。
- **算法**采用三点中值、五点均值和基线跟踪。自适应阈值搜索峰，264 ms 不应期。连续两个合格 RR 后才给平滑心率，至少 30 秒且至少 16 个相邻差后才计算 RMSSD。异常 RR 会打断累计。阈值是原型初值，需实测。HRV 不能单独判定疲劳。
- **运动**单测设 GREEN=false、MOTION=true。静置及活动各 30 秒，记录有效秒数和 `active`。约 25 Hz，1 秒内少于 15 点视为未知，动态加速度超过 0.10 g 的占比达到 20% 判为活动。手腕动作无法证明已起身。

## 可复现检查

在装有 g++ 或 clang++ 的电脑运行 `python tools/sensors.py test`。测试只用合成信号、模拟寄存器与内存缓冲，未把模拟读数编入固件。AI 协助实现接口、驱动、算法和测试。当前五组电脑测试通过，包含倒置信号、漂移、噪声、800/840 ms 交替 RR（RMSSD 40 ms）、两种光学位宽、FIFO 溢出、拔插恢复、活动与双游标。独立自检工程用 Arduino ESP32 2.0.12 核心和 Xtensa ESP32-S3 工具链直接编译链接通过。Arduino IDE、烧录、实物信号、Wi-Fi 并发及电池续航待现场验证。请仅在公开仓库记录去标识汇总，不上传个人波形。
