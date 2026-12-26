# 给成员 A：传感器交接

> 目标：让 `sensorData` 里是**真实、有效、及时**的数据；B 的屏幕已经能显示这些字段。

## 0. 你现在就能做的事

1. 打开 `firmware/FocusLink/Sensors.cpp`。当前是 B 放的模拟实现（合成 ECG/HR/SpO2/HRV/环境），仅用于联调。
2. 保留文件里的全局量定义和两个函数签名：
   ```cpp
   SensorData sensorData;
   void initSensors();
   void updateSensors();
   ```
3. 用真实传感器代码替换 `initSensors()` / `updateSensors()` 内部即可。**不要改 `Sensors.h` 的函数签名**；如果确实需要新字段，先在群里确认后改 `DataTypes.h`。
4. B 的 `DisplayUI.cpp`、C 的 `StudyManager.cpp`/`Communication.cpp` 都只读 `sensorData`，你改实现不会影响他们。

## 1. 接线（与 `BoardConfig.h` 一致，先和 B 确认再焊）

| 器件 | 接法 |
|---|---|
| AD8232 VCC/GND | 3V3 / GND |
| AD8232 OUTPUT | **ADS1115 A0**（不是 GPIO17） |
| AD8232 SDN | 3V3 |
| AD8232 LO+ / LO- | GPIO18 / GPIO21（数字输入，可选） |
| ADS1115 | TCA9548A 通道 2；地址 0x48；I2C 到 Wire1（GPIO15/16） |
| MAX30102 | TCA9548A 通道 1 |
| MAX30105 | TCA9548A 通道 0 |
| TCA9548A | 地址 0x70；VIN=3V3；A0-A2=GND；SDA/SCL=GPIO15/16 |
| QMI8658（板载） | 和触摸共用 Wire（GPIO6/7），不要重新 `Wire.begin()` |

**为什么不直接接 GPIO17**：ESP32-S3 的 ADC2（GPIO11~20）和 WiFi 共用；FocusLink 要开 WiFi，所以 AD8232 的模拟量必须经 ADS1115 走 I2C。LO+/LO- 是数字输出，可以接 GPIO18/21，不占 ADC。

MAX30105 和 MAX30102 都是 I2C 地址 0x57，必须由 TCA9548A 分通道，不能挂同一条总线。

## 2. 需要填的字段

```cpp
sensorData.heartRate;        // BPM
sensorData.spo2;             // %
sensorData.hrv;              // RMSSD，ms
sensorData.ecg;              // ADS1115 原始码
sensorData.environment;      // MAX30105 相对值
sensorData.ecgValid;         // 心电有效
sensorData.ppgValid;         // 手指/血氧有效
sensorData.hrvValid;
sensorData.environmentValid;
sensorData.moving;           // 扩展项
sensorData.motionValid;      // 扩展项
sensorData.sampleSeq++;      // 每次产生新的心电采样 +1
```

**`sampleSeq` 必须实现**：B 的 `updateDisplay()` 只在它变化时把 `ecg` 送入波形缓冲。如果不递增，心电页面会不动或重复画同一点。

## 3. 推荐实现顺序

1. **ADS1115 + AD8232**：先读原始码，确认 0~3.3V 范围、基线、信号；再做滤波/R 峰/RR/RMSSD。
2. **MAX30102**：先确认型号（30100/30102 驱动不同）、I2C 地址、手指在位检测；再做 HR/SpO2。
3. **MAX30105**：先读红/IR/绿原始值；再建基线、检测遮挡/颗粒变化；做滤波和误报抑制。
4. **QMI8658**：用官方示例读加速度，做 `moving`/`motionValid`（可选，但项目分析会用到活动状态）。
5. 所有传感器脱开/无效时，把对应 Valid 置 false，不要保留旧值冒充有效。

## 4. AD8232 安全要求

- 电极贴人体时使用**独立电池**，断开 USB 和市电；按现场老师要求操作。
- 先接好电极/导线，再上电；不要带电插拔电极。
- 如果同时调试 USB，先不贴电极；确认安全后再用电池做人体采集。
- 本项目是教学原型，不做医疗诊断。

## 5. 验收清单（请在群里回报）

- [ ] 能读到 ADS1115 原始心电码，屏幕 ECG 页有波形（或临时用串口看到）。
- [ ] R 峰/RR 稳定，`heartRate` 与手指脉率大致一致。
- [ ] `hrv` 输出 RMSSD；有效 RR 不足时 `hrvValid=false`。
- [ ] MAX30102 手指在位/离位切换时 `ppgValid` 正确；重新放回后 B 的屏幕能恢复显示。
- [ ] MAX30105 用纸片遮挡能触发 `environment` 变化；有基线/去抖；说明这只是遮挡测试，不是真实烟雾浓度。
- [ ] 任何传感器异常时，对应 `Valid=false`，B 显示 `--`。
- [ ] 主循环不卡顿（B 的 UI 是独立任务，但 `updateSensors()` 仍要避免长 `delay`）。

## 6. 可能需要额外库

- SparkFun MAX3010x Sensor Library（MAX30105/MAX30102）
- Adafruit ADS1X15（ADS1115）
- QMI8658 驱动可从 Waveshare 官方示例复制
- 这些库由 A 加到自己的编译环境；B 的当前工程只依赖 ESP32 core

如果你需要 B/C 配合改 `DataTypes.h`（例如增加字段），先发消息确认，避免三人代码合并冲突。
