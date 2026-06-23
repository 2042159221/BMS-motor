---
title: BMS-教材实现链路整理
tags:
  - project
  - embedded
  - bms
  - stm32
  - freertos
created: 2026-06-14
type: project
summary: 将 BMS 教材 DOCX 中的实现内容中性化整理为 BQ769 初始化、I2C CRC、采样换算、保护阈值、OLED 显示和 CAN 控制链路。
---

# BMS-教材实现链路整理

## 整理说明

本页整理教材 DOCX 中真正有工程价值的部分：需求、模块边界、公式、寄存器、任务链路和控制流程。IDE 截图、Keil/CubeMX 操作步骤、课程标题和无关宣传文字均不纳入整理层。

## 项目架构

教材中的系统可重构为以下结构：

```mermaid
flowchart TD
    Battery[5S 18650 电池组]
    BQ[BQ7692003PWR AFE]
    MCU[STM32F103C8T6]
    Display[OLED 显示]
    CAN[CAN 控制]
    RS485[RS485/Modbus 预留]
    LoRa[LoRa 预留]
    Gateway[MQTT/CAN 网关]

    Battery --> BQ
    BQ <-->|I2C + CRC| MCU
    MCU --> Display
    MCU <-->|CAN| CAN
    MCU <-->|RS485| RS485
    MCU <-->|SPI| LoRa
    Gateway -->|CAN 命令| CAN
```

软件层次可表达为：

```mermaid
flowchart TD
    App[应用层: 电压/电流/温度/SOC/显示/CAN 控制]
    Interface[接口层: OLED 接口 / BQ769 接口]
    Driver[驱动层: HAL I2C / CAN / GPIO]
    RTOS[中间层: FreeRTOS 任务调度]
    Common[公共层: 日志 / 工具函数 / 查表]
    App --> Interface --> Driver --> RTOS --> Common
```

这张图只作为教材原始口径复现。更工程化的实现建议见 [[BMS-需求规格说明]] 和 [[BMS-CubeMX与FreeRTOS软件架构设计]]，不要照搬为松散的全局调用。

## BQ769 初始化链路

教材主线：

1. BQ769 可能独立由电池供电，MCU 复位不等于 BQ769 复位。
2. 初始化时先让 BQ769 进入 SHIP，再唤醒到 NORMAL。
3. 唤醒后读取增益和偏移。
4. 配置 ADC、温度源、库仑计数器、保护阈值和 FET 控制。
5. 进入周期采样。

```mermaid
stateDiagram-v2
    [*] --> MCU_Start
    MCU_Start --> BQ_Ship: 写 SYS_CTRL1 SHUT_A/SHUT_B 序列
    BQ_Ship --> Wake_TS1: 拉高 TS1/WAKEUP
    Wake_TS1 --> Wait_Boot: 等待启动
    Wait_Boot --> Load_Calibration: 读取 ADCGAIN/ADCOFFSET
    Load_Calibration --> Config_Registers: SYS_CTRL/PROTECT/CC_CFG
    Config_Registers --> Normal_Sampling
    Normal_Sampling --> Fault: SYS_STAT/ALERT
    Fault --> Clear_And_Recover: 清状态并按策略恢复
    Clear_And_Recover --> Normal_Sampling
```

## I2C CRC

BQ7692003PWR 属于 CRC 版本，教材使用的 8 位地址为：

```text
write = 0x10
read  = 0x11
```

对应 7 位地址为 `0x08`。

CRC 规则：

- 多项式：`x^8 + x^2 + x + 1`，即 `0x07`。
- 初始值：`0x00`。
- 单字节写：CRC 覆盖 `slave address + register address + data`。
- 读操作：第一个返回字节的 CRC 覆盖 `slave address + data`；后续字节的 CRC 覆盖单个 data。

工程建议：

- CRC 错误要返回明确错误码，不要只打印。
- OLED 与 BQ 共用 I2C，总线访问要用 mutex，不建议只用长临界区屏蔽调度。
- I2C 超时后要支持 bus recovery，否则一次 NACK 可能导致任务永久卡死。

## 寄存器配置要点

| 寄存器 | 教材用途 | 工程化注意 |
| --- | --- | --- |
| `SYS_CTRL1` | `ADC_EN`、`TEMP_SEL`、SHIP 控制 | 温度源选择会影响 TS1 读数 |
| `SYS_CTRL2` | `CC_EN`、`DSG_ON`、`CHG_ON` | CHG/DSG 语义必须实测确认 |
| `PROTECT1` | SCD 短路保护 | 阈值与 `RSNS`、检流电阻相关 |
| `PROTECT2` | OCD 放电过流保护 | 阈值应按目标电流重算 |
| `PROTECT3` | OV/UV 延时 | 示例 8s 不能盲目照抄 |
| `OV_TRIP` | 单体过压阈值 | 需用 gain/offset 反算寄存器 |
| `UV_TRIP` | 单体欠压阈值 | 需用 gain/offset 反算寄存器 |
| `CC_CFG` | 库仑计数器推荐配置 | 上电后写 `0x19` |

教材示例阈值：

```text
OV protect  = 4.25 V
OV relieve  = 4.10 V
UV protect  = 2.80 V
UV relieve  = 3.00 V
shutdown    = 2.80 V
balance     = 3.30 V
```

这些数值只能作为开发初始口径，正式参数必须按电芯规格、负载、电流能力和安全策略复核。

## 采样换算

### 单体电压

```text
Vcell_mV = ADC * GAIN_uV_per_LSB / 1000 + OFFSET_mV
```

教材代码把 `GAIN` 转为 mV/LSB 使用：

```text
gain = (365 + ADCGAIN) / 1000.0
Vcell_V = (ADC * gain + offset_mV) / 1000.0
```

### 电池包电压

```text
Vbat_mV = 4 * GAIN_uV_per_LSB * ADC / 1000 + cell_count * OFFSET_mV
```

教材中 `BAT` 寄存器存储的是总压的 1/4，因此公式中有 `4 * gain * ADC`。

### 电流

BQ769 的库仑计数器 LSB 为 `8.44uV`。本板检流电阻为 `5mΩ`。

```text
Vsense_V = CC_ADC * 8.44uV
I_A = Vsense_V / 0.005Ω
```

注意：

- `CC_ADC` 是有符号值，方向不能随意取绝对值。
- 电流符号要结合板级电流方向实测。
- 静态零点偏移需要标定或滤波。

### 温度

外部 NTC 测量链路：

```text
VTSX = ADC * 382uV/LSB
RTS = 10000 * VTSX / (3.3 - VTSX)
```

Steinhart-Hart 公式：

```text
T_K = 1 / (A + B*ln(R) + C*(ln(R))^3)
T_C = T_K - 273.15
```

教材引用 103AT 参数示例：

```text
A = 0.003354017
B = 0.000256985
C = 0.000002620
```

但实板 NTC 为 `MF52A103F3950`，建议优先用该规格书的阻温表或 B=3950 参数重新生成查表。

### SOC

教材采用 OCV 查表估算 SOC：

| 单体电压 | SOC 近似 |
| --- | --- |
| `4.20V` | `100%` |
| `3.85V` | `50%` |
| `3.70V` | `20%` |
| `3.30V` | `0%` |

温度补偿形式：

```text
SOC_adj = SOC_table * (1 + Kt * (T - 25))
```

风险：

- OCV 法只适合静置或小负载场景。
- 负载、电芯老化和温度都会改变电压-SOC 曲线。
- 项目展示可以用 OCV，产品级估算应考虑库仑积分与校准。

## FreeRTOS 任务模型

教材中可整理为三个任务：

```mermaid
flowchart TD
    Start[App_Main]
    Start --> DisplayTask[display_task: OLED 初始化与刷新]
    Start --> BatteryTask[bat_task: BQ769 初始化与周期采样]
    Start --> CanTask[can_task: CAN 接收控制命令]

    BatteryTask --> Snapshot[更新 BMS 状态快照]
    DisplayTask --> Snapshot
    CanTask --> Control[调用充放电控制]
    Control --> Snapshot
```

工程化建议：

- `BatteryTask` 是数据生产者。
- `DisplayTask` 只消费状态快照。
- `CanTask` 只解析命令并提交控制请求。
- BQ769 驱动不应被多个任务直接调用。

## OLED 显示

教材显示内容：

- 标题。
- 总电压。
- 电流。
- 温度。
- SOC。

整理层已去掉非技术来源标识，建议标题只显示：

```text
BMS
```

或者：

```text
Battery Manager
```

## CAN 控制链路

教材 BMS 板接收：

| CAN ID | 数据 | 动作 |
| --- | --- | --- |
| `0x01` | `01` | 开启充电 |
| `0x01` | `00` | 关闭充电 |
| `0x02` | `01` | 开启放电 |
| `0x02` | `00` | 关闭放电 |

网关侧链路：

```mermaid
sequenceDiagram
    participant Console as 控制台/MQTT
    participant Gateway as 网关板
    participant CAN as CAN 总线
    participant BMS as BMS 控制板
    participant AFE as BQ769

    Console->>Gateway: JSON {"cmd":"charge","status":"on"}
    Gateway->>CAN: ID 0x01, data 01
    CAN->>BMS: 命令帧
    BMS->>AFE: 写 CHG/DSG 控制位
    AFE-->>BMS: 状态/故障
    BMS-->>CAN: 建议回传执行结果
```

工程化补充：

- 命令必须校验 ID、DLC、数据范围和当前故障状态。
- 执行后应回传真实状态，而不是默认认为写寄存器成功。
- 充放电命令不能覆盖 BQ769 硬件保护。

## 实测说明

教材最后用万用表观察放电口电压变化。应明确一点：

> 输出端看到电压下降但没有完全归零，不一定代表仍有实际放电能力，可能是内部弱通路、泄放电阻或高阻测量造成的“虚电压”。

正式验证必须至少包含：

- 空载电压。
- 带负载电压。
- MOS 栅极电压。
- BQ769 寄存器状态。
- `SYS_STAT` 故障位。

## 相关链接

- [[BMS-需求规格说明]]
- [[BMS-实板网表硬件资源整理]]
- [[BMS-芯片资料与接口约束]]
- [[BMS-CAN通信串讲与项目应用]]
