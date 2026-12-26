# Windows、网页与手环联调

## 版本与合并

2026-12-26 通过 [GitHub](https://github.com/jiboren/FocusBand/commit/19b638a24509c04fb8e5241fbb6ed0fa07235b27) 查看 main。根目录有 Windows 程序和压缩包，desktop 只列出 README。远端 FocusLink 目录缺少本地工程的 .ino、BoardConfig.h 和屏幕触摸驱动。远端 DataTypes.h 默认 FOCUSLINK_USE_A=0，模拟状态不能触发桌面联动。此处仅核过目录、开关和关键代码，未逐字节比对整个仓库。

基于本地 96c126a，先在 581797f 补齐此前未跟踪的 ABC 文件。05daaa3 加入轮次、热点初始化重试和网页同步保护，ce962e3 增加 Windows 保护逻辑与共享测试。保留 GPIO、触摸交互、20/10 秒默认时长和 A 端驱动。合并到团队分支时保留远端 SensorCheck、examples、tools 及模拟分支。特别注意远端 Communication.cpp 同时支持模拟与驱动，本包只含 ABC 实机路径。不要直接用本包替换 main。

## 状态与控制

GET /state 和 /report 返回 JSON。boot 标识本次上电，session 为本次启动内的轮次，rev 为操作版本。设备累计专注 ms 在运行中增长，普通时间推进不必增加 rev。POST /settings 及 /control 采用表单编码，必须回传最近读取的 boot、rev。新版网页也回传 session，旧客户端可省略。冲突返回 409，重新读取并由用户决定是否操作。字段无效或不支持的状态切换返回 400。断线或丢失应答时不自动重发命令。热点首次建立失败后每隔约 5 秒重试，不重置计时。此改动未覆盖运行中热点自身关闭的情况。

| mode | 含义 | 已启用联动时的行为 |
|---|---|---|
| 0 | 待机 | 等待开始 |
| 1 | 专注 | 遮屏 |
| 2 | 暂停 | 解除遮罩，保留联动 |
| 3 | 到点提醒 | 保持遮罩 |
| 4 | 休息 | 解除遮罩，保留联动 |
| 5 | 结束 | 解除并停用 |

## 本次验证

- .NET Framework 编译成功，71 项断言通过，包含窗口控件边界、计时冻结、断线、重置、非法数据、状态回放。未实际占用用户桌面。多显示器和物理按键待验。
- 网页脚本分别在 HTML 与固件内置页各通过 57 项断言，两套使用相同用例。Chromium 测试通过 320、390、820、1366 像素宽度、导出、冲突恢复、刷新和掉线重连。网络为模拟响应。
- MSVC 编译真实 StudyManager.cpp 和 Communication.cpp，使用桩替代 Arduino、网络和传感器。覆盖热点初始化重试、计时、冲突、时钟回绕及 20 批共 3750 个模拟心电点。tests/guard.jsonl 是该测试生成的十条模拟报文，demo=false 仅为复现 ABC 协议，绝非真机采样。网页和桌面端共同回放这组数据。
- 当前环境拒绝本机 TCP 回环。实际 HTTP 传输未验证。Arduino-ESP32 2.0.17 的 xtensa-esp32s3-elf-g++ 在启动时出现 Illegal System DLL Relocation，未生成可用固件。没有烧录或更改开发板备份。

## 复测

从完整解压的根目录运行。C++ 需要 Visual Studio x64 开发人员命令提示符。浏览器测试需要 Node.js、Playwright 和可用 Chromium，可设置 CHROMIUM 指向浏览器程序。使用 cmd.exe 进行以下重定向。

```bat
cl /nologo /utf-8 /EHsc /std:c++17 /Itests tests\check.cpp FocusLink\StudyManager.cpp /Fe:check.exe
check.exe > samples.jsonl
python tests\verify.py samples.jsonl
check.exe --guard > tests\guard.jsonl
call desktop\verify.cmd --batch
node tests\web.cjs tests\guard.jsonl
node tests\layout.cjs
```

允许本机回环的环境可选运行 desktop\build\Checks.exe --ui --replay tests\guard.jsonl --http。仅在 127.0.0.1 临时端口模拟返回数据，不能代替真机验证。

## 真机验收顺序

1. B 核对板卡、引脚、固件版本和备份，在可用工具链上完成交叉编译。真机烧录由负责人确认后单独进行。
2. 连接串口所示热点，运行 Windows 程序，连接后先不开遮罩。打开手环网页，对比版本、轮次、时间和最近操作来源。手环和网页交替开始、暂停、继续，检查一致性。
3. 在待机时启用联动。按上表检查提醒、休息、自动恢复和结束。测试 Esc 后手环继续计时但电脑不再遮屏。
4. 专注中让设备离线，观察约 5 秒后恢复桌面。重连后核对状态更新但不自动遮屏。重置后确认网页没有上一轮统计。
5. 单独验收传感器信号、时间戳和丢样。ECG 和环境光学默认关闭，保持原接线与启用条件。按 README 做同条件对照并保存结果。
