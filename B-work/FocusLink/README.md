# FocusLink 圆屏/多传感器固件（成员 B + C，主线）

> **团队决定：FocusLink 作为主线**——WiFi/HTTP 通信、手环独立计时、电脑负责数据展示和学习管理；原来的 **BandLink（BLE + QMI8658）保留为备用**，两条线尚未合并。  
> 当前状态：**已编译并在 COM6 实物上烧录启动，UI 已美化，WiFi/HTTP、阈值同步、HRV/久坐告警和报告统计已实测**（ESP32 2.0.17）；`Sensors.cpp` 仍为模拟数据；屏幕/触摸/电池待人工确认。C 的通信和电脑端不再是占位。

## 这条线是什么

FocusLink 走的是“手环自己带圆屏、自己计时、自己显示”的路线：

- 1.28 寸圆屏 + CST816S 触摸；
- AD8232 心电（经 ADS1115）、MAX30102 血氧/脉率、MAX30105 环境；
- B 的 6 个页面：首页 / 生理 / 心电 / 环境 / 休息 / 帮助；
- 学习计时、三色状态、进度圆环、心电波形、呼吸动画、电池显示；
- C 的 WiFi + HTTP：手环创建热点，电脑浏览器访问手环网页；
- C 的电脑端 5 个区域：控制中心、实时生理与环境、智能提醒、休息管理、学习报告；
- C 的 HRV/心率/久坐规则由 `StudyManager.cpp` 统一判定，手环端 `level`/`alertMask` 驱动显示，电脑端读取同一份状态。

BandLink 走的是“手环只上报腕部活动，电脑网页负责计时”的路线，使用 BLE：

- `BandLink/BandLink.ino`：QMI8658 活动检测 + BLE 通知/指令；
- 根目录 `index.html`：电脑端学习工作台。

两条线目前不能同时跑在同一块板子上。团队已决定以 FocusLink 为主线，BandLink BLE 保留为备用；**本分支没有改动 `BandLink/` 和 `index.html`。**

## 已完成的 B 部分

| 文件 | 说明 |
|---|---|
| [FocusLink.ino](FocusLink.ino) | 主程序；`setup` 先起 WiFi/HTTP，再起显示；主循环顺序按三人分工 |
| [BoardConfig.h](BoardConfig.h) | 引脚、TCA9548A、ADS1115、电池分配 |
| [DisplayUI.h](DisplayUI.h) | 只暴露 `initDisplay/handleTouch/updateDisplay` |
| [DisplayUI.cpp](DisplayUI.cpp) | 圆屏 UI、触摸手势、页面、电池、UI 任务 |
| `DEV_Config.*` `LCD_1in28.*` `GUI_Paint.*` `CST816S.*` `font*.cpp` | Waveshare 官方板级/屏/触摸/字库驱动（`GUI_Paint.cpp` 已修文字前景/背景色传反） |

### 触屏：坐标软件手势

`CST816S` 部分固件的硬件 `gestureID` 恒为 NONE，旧代码只读 `gestureID` 会表现为“触屏完全不响应”。现在 `handleTouch()` 每 8ms 主动轮询 X/Y/points，软件识别单击、双击（350ms 窗口）、长按（700ms）、左右滑/下滑（>35px）。单击延后 350ms 确认给双击留窗口；长按只在黄/红提醒时稍后提醒。  
启动日志有 `[UI] touch version=... info=...`，本板实测 info=`B5 38 02`，触摸芯片 I2C 在线。

### 圆屏 UI 美化

- HOME：7 段大号计时、薄荷绿进度环、状态胶囊、HR/SpO2 胶囊、HRV/AIR、BAT、SWIPE；
- VITALS：心形/水滴/脉搏图标 + 圆角卡片；
- ECG：圆角波形卡、网格、心电光晕、HR 胶囊；
- AIR：环境填充图、ENV 胶囊、活动状态胶囊、电池电压；
- BREATH：发光呼吸圆、8 秒进度弧、INHALE/EXHALE、休息倒计时；
- HELP：图标化手势说明。
- 预览图：[docs/ui-preview.png](docs/ui-preview.png)（从实物帧缓冲导出）。

## 已完成的 C 部分

| 文件 | 说明 |
|---|---|
| [Communication.cpp](Communication.cpp) | 热点 + HTTP：`/` `/state` `/ecg` `/report` `/control` `/settings` |
| [StudyManager.cpp](StudyManager.cpp) | 专注/休息/忽略 + HRV/心率/久坐规则 + `alertMask`/`level` |
| [DataTypes.h](DataTypes.h) | 公共结构体和 `StudyState` 的告警/阈值字段 |
| [WebPage.h](WebPage.h) | 由 `web/index.html` 嵌入的完整电脑端网页 |
| [web/index.html](web/index.html) | 电脑端 5 区域网页，支持 `?mock=1` 本地预览 |
| [tools/embed_webpage.py](tools/embed_webpage.py) | 生成 `WebPage.h` 的脚本 |

电脑端热点：SSID `FocusLink`，密码 `focuslink123`，地址 `http://192.168.4.1/`。  
默认阈值：心率上限 120 BPM、HRV 低值 30 ms、久坐 30 秒（演示模式）。

> **setup 顺序注意**：WiFi 必须在 UI 任务启动前初始化；实测 core 2.0.17 上先 `initDisplay()` 再 `WiFi.mode()` 会触发 `heap_tlsf.c` 断言。仓库里已是 `initCommunication() -> initDisplay() -> initSensors()`；主循环的五个调用顺序不变。

## 编译记录

- 环境：Arduino-ESP32 **2.0.17**，板型 ESP32S3 Dev Module；
- 选项：Flash 16MB / **PSRAM QSPI（enabled）** / Flash QIO / Partition 16M (3MB APP/9MB FATFS) / **USB CDC On Boot Disabled**；
- 结果：`Sketch uses 847325 bytes (26%)`，全局变量 49232 bytes (15%)；
- 已在 COM6 实物烧录；`dist/` 里是最终 QSPI/UART 版镜像。屏幕/触摸/电池仍建议人工确认。
- 实物 HTTP 实测：`/state`、`/ecg`、`/report`、`/settings`、`/control` 均通过；把阈值设为 HRV<100、久坐 10s 后，12 秒得到 `alertMask=5`、`level=1`，稍后提醒 8 秒后重新告警。

> 重要：这台 Waveshare 板子的 ESP32-S3R2 是 **2MB Quad SPI PSRAM**，不是 OPI。选 OPI 会在启动时报 `opi psram: PSRAM ID read error`；`sketch.yaml` 已固定为 `PSRAM=enabled`、`CDCOnBoot=default`。
>
> 显示帧缓冲必须用内部 RAM（`heap_caps_malloc(..., MALLOC_CAP_INTERNAL)`）；不要改回 `ps_malloc`。实测 PSRAM 帧缓冲在 SPI 刷屏/串口抓帧时读到全 0，屏幕会黑。`GUI_Paint.cpp` 的 `Paint_DrawString_EN` 也必须保持 `Color_Foreground, Color_Background` 的正确顺序，否则文字会变反色/色块。  
> 触屏不要只依赖 CST816S 的 `gestureID`；当前用 X/Y/points 轮询 + 软件手势，部分芯片固件 gestureID 恒为 NONE。

> 仓库现有 BandLink 说明写的是 2.0.12。B/C 本分支在 2.0.17 上验证；团队最好统一一个 core 版本，必要时在 2.0.12 上重测。

## 硬件方案（为什么和 BandLink 的 QMI8658 不同）

- 触摸/IMU 继续用板载 I2C（GPIO6/7）；
- 外接传感器走 **Wire1（GPIO15/16）+ TCA9548A**：ch0=MAX30105，ch1=MAX30102，ch2=ADS1115；
- MAX30102/MAX30105 都是 0x57，必须分通道；
- **AD8232 不能直接接 GPIO17**：WiFi 启用后 ESP32-S3 的 ADC2 被 WiFi 占用，所以 AD8232 的 OUTPUT 走 **ADS1115**；
- AD8232 LO+/LO- 可接 GPIO18/21；
- 电池 P1 MX1.25，GPIO1 分压 ×3；
- 详细引脚见 [BoardConfig.h](BoardConfig.h)。

## 接口与文档

- [公共接口](docs/公共接口.md)
- [给 A 的传感器交接](docs/给A的交接.md)
- [给 B 的手环交接](docs/给B的交接.md)
- 可烧录镜像：[dist/FocusLink-merged.bin](dist/FocusLink-merged.bin)
- 网页生成：`python tools/embed_webpage.py web/index.html WebPage.h`
- 圆屏预览：[docs/ui-preview.png](docs/ui-preview.png)

> 请先看 [公共接口](docs/公共接口.md)。三个全局量 `sensorData/studyState/deviceState` 的归属、主循环顺序、A/B/C 的公开函数都已经固定。

## 下一步

1. A 替换 `Sensors.cpp`，按 `BoardConfig.h` 接通 AD8232+ADS1115、MAX30102、MAX30105，并维护 `sampleSeq`/有效位。
2. B 负责屏幕/触摸/电池最终人工确认和主程序合并；`BandLink` BLE 版本保留在仓库中作为备用，不参与当前主线合并。
3. 联调时重点验证：A 真实数据接入后 C 的 HRV/心率/久坐规则在无效数据上不误报；WiFi + 屏幕 + 传感器同时工作时的供电稳定。
4. 演示前把 `DataTypes.h` 的 `FOCUSLINK_DEMO_MODE` 从 1 改为 0，重新编译烧录。

## 本分支的来源

来自 B + C 的本地工作区，包含本目录的固件/网页/文档/镜像；本地便携工具链、编译日志和构建脚本不在仓库内，也不作为仓库依赖。
