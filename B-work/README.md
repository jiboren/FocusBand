# FocusBand 学习工作台

记录学习进度，在休息结束后提示从哪里继续。团队采用 **FocusLink** 方案。手环独立计时，电脑通过 Wi-Fi 和 HTTP 展示数据、管理学习任务。

## B 的圆屏工程

本目录保留 B 于 2026-12-26 提交的独立版本。先看 [B 的交接状态](STATUS.md) 和 [原工程说明](FocusLink/README.md)。A、C 使用的工程位于仓库根目录的 [FocusLink](../FocusLink/)，分工与验收要求见 [团队任务清单](../README.md)。

| 模块 | 提交时的状态 | 还要验证什么 |
| --- | --- | --- |
| B 的圆屏和触摸 | 已完成六个页面、内部 RAM 帧缓冲、文字颜色修复及坐标手势识别 | 连续刷屏时的触摸响应、花屏和电池读数 |
| B 随附的 C 端版本 | 据 B 记录，使用 Arduino-ESP32 2.0.17 编译并上板启动，已测试 Wi-Fi、HTTP、阈值同步、提醒和报告 | 根目录 C 的接口已更新，仍需重新联调 |
| B 随附的传感器 | 使用模拟数据，保留了 TCA9548A 和 ADS1115 的旧接线设计 | 按 [A 的 Rev3 接线核对单](../FocusLink/WIRING.md) 核对实物和固件，再验证真实采样 |

本目录的固件用于复现 B 的测试。请勿根据这份快照改焊直连版硬件，也不要用它的模拟值验收真实传感器。手腕活动不能直接证明起身或行走。

## 备用方案 BandLink

早期原型由电脑网页计时，腕带通过 BLE 上报活动。团队保留这一方案作为历史参考。以下记录对应 [早期版本 808956e](https://github.com/jiboren/FocusBand/blob/808956eb45509a1f8d9c1daa26da8f0563247f35/README.md)。当时网页和模拟蓝牙测试通过，真实蓝牙连接仍待验证。

### 在单独目录复现旧版网页

安装 Python 3 和 Chrome 后执行以下命令。

```sh
git clone https://github.com/jiboren/FocusBand.git FocusBand-legacy
cd FocusBand-legacy
git switch --detach 808956e
python -m http.server 8000 --bind 127.0.0.1
```

用 Chrome 打开 [本地工作台](http://localhost:8000/)。选择「快速演练」并开始任务，约 20 秒后进入提醒。开始休息，模拟活动持续 5 秒后确认，检查是否显示上次留下的进度备注。结束后导出记录。

真机测试请选择「日常计时 / 蓝牙」，在 Windows Chrome 中连接 FocusBand。默认专注 45 分钟，连续活动 30 秒后需本人确认。缺失的传感器数据不应计为静止。

### 旧版工作记录与测试结果

| 2026-12-26 检查项 | 结果 | 证据与范围 |
| --- | --- | --- |
| [网页](https://github.com/jiboren/FocusBand/blob/808956eb45509a1f8d9c1daa26da8f0563247f35/index.html) | 通过 | 快速演练、推迟后再次提醒、活动确认、恢复备注、导出记录。日常模式无设备时可手动休息，不计入活动达标次数 |
| 页面宽度 | 通过 | Chrome 在 320、390、820 像素视口下均无横向溢出 |
| [模拟蓝牙](https://github.com/jiboren/FocusBand/blob/808956eb45509a1f8d9c1daa26da8f0563247f35/tests/smoke.py) | 通过 | 注入静止和活动通知，捕获指令 F → A → B → F，断开后显示无活动数据。测试加速了计时 |
| [腕带固件](https://github.com/jiboren/FocusBand/blob/808956eb45509a1f8d9c1daa26da8f0563247f35/BandLink/BandLink.ino) | 待验证 | 已实现传感器读取、BLE 通知和指令串口输出。当前环境缺少编译工具链，未做实物测试。暂无屏幕或振动反馈 |

在旧版仓库根目录复测。当时使用 Python 3.13、Playwright 1.64.0 和本机 Chrome。

```sh
python -m pip install playwright
python tests/smoke.py
```

成功时依次输出 `local passed` 和 `BLE mock passed; OK`。测试使用模拟设备，不需要启动本地服务器。

### 旧版固件与通信约定

目标板为 Waveshare ESP32-S3-Touch-LCD-1.28 Rev3。使用 Arduino ESP32 2.0.12，选择 ESP32S3 Dev Module，打开 [BandLink.ino](https://github.com/jiboren/FocusBand/blob/808956eb45509a1f8d9c1daa26da8f0563247f35/BandLink/BandLink.ino)。QMI8658 使用 SDA 6、SCL 7，串口波特率 115200。

| BLE 项目 | UUID | 用途 |
| --- | --- | --- |
| 服务 | `a53a0001-1724-4d9a-9a66-5045fb100002` | 设备名 FocusBand |
| 通知 | `a53a0002-1724-4d9a-9a66-5045fb100002` | 每秒上报一次，`M,0` 低活动、`M,1` 活动、`M,?` 未知 |
| 写入 | `a53a0003-1724-4d9a-9a66-5045fb100002` | `F` 专注或恢复、`A` 提醒、`B` 休息、`I` 空闲 |

固件约每秒采样 25 次，有效样本少于 15 个时报告未知。动态加速度超过 0.10 g 的样本占比达到 20% 时报告活动。这些是初始阈值，需要按实测结果调整。
