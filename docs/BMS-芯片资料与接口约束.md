---
title: BMS-芯片资料与接口约束
tags:
  - project
  - embedded
  - bms
  - datasheet
  - hardware
created: 2026-06-14
type: project
summary: 整理 BQ769x0、MF52A103F3950 NTC、TJA1050、MAX13487、LLCC68、M24C02、OLED 和电源链路对 BMS 固件的接口约束。
source:
  - raw/BMS/BQ76930.pdf
  - raw/BMS/C13879_NTC热敏电阻_MF52A103F3950+(A1)_规格书_WJ38944.PDF
  - raw/BMS/Netlist_BMS控制板_2026-06-13.tel
---

# BMS-芯片资料与接口约束

## BQ769x0 家族定位

原始手册覆盖 `BQ76920/BQ76930/BQ76940` 家族：

| 型号族 | 支持串数 | 封装 | 本项目关系 |
| --- | --- | --- | --- |
| `BQ76920` | 3-5 串 | 20-TSSOP | 实板 `BQ7692003PWR` 属于这一类 |
| `BQ76930` | 6-10 串 | 30-TSSOP | 手册文件名出现，但不是实板 AFE |
| `BQ76940` | 9-15 串 | 44-TSSOP | 不用于本板 |

所以本项目所有固件配置应按 5 串 BQ76920 版本处理。

## BQ7692003PWR 关键能力

| 能力 | 说明 | 固件含义 |
| --- | --- | --- |
| 单体电压 ADC | 内部 ADC 测量各节电压 | 周期读取 `VC1-VC5` |
| 温度测量 | 支持内部温度和外部热敏电阻 | 本板 `TSI` 接 NTC/唤醒链路 |
| 库仑计数器 | 16 位积分 ADC 测量 `SRP-SRN` | 通过 `5mΩ` 检流电阻换算电流 |
| 硬件保护 | OV、UV、OCD、SCD | 保护阈值由寄存器设置 |
| FET 驱动 | `CHG`、`DSG` 低侧 N 沟 MOS 驱动 | 控制充放电路径 |
| ALERT | 故障或数据就绪中断 | 接 MCU `PB12` |
| I2C + CRC | 7 位地址 `0x08`，CRC 版本 | 读写必须带 CRC8 |
| SHIP 模式 | 超低功耗运输/关断模式 | TS1/WAKEUP 唤醒 |

## BQ769 引脚约束

| 引脚 | 网表网络 | 固件关注点 |
| --- | --- | --- |
| `DSG` | `DSG` | 放电 FET 驱动，语义需实测闭环 |
| `CHG` | `CHG` | 充电 FET 驱动，语义需实测闭环 |
| `SCL/SDA` | `SCL/SDA` | 与 OLED、EEPROM 共用 I2C |
| `TS1` | `TSI` | NTC 测温与唤醒语义 |
| `SRP/SRN` | `SRP/SRN` | 电流采样，毫伏级噪声敏感 |
| `ALERT` | `ALERT` | 中断或轮询，故障后需清状态 |
| `VC0-VC5` | 多个电池节点 | 5 串差分采样，不能接错顺序 |

## BQ769 公式速查

### 增益与偏移

`ADCGAIN1/ADCGAIN2` 拼出增益修正字段，`ADCOFFSET` 提供偏移。教材中使用：

```text
GAIN = 365uV/LSB + ADCGAIN
OFFSET = ADCOFFSET mV
```

### 单体电压

```text
Vcell = GAIN * ADC_value + OFFSET
```

### 总压

```text
Vbat = 4 * GAIN * ADC_bat + cell_count * OFFSET
```

### 电流

```text
Vsense = CC_ADC * 8.44uV
I = Vsense / 0.005Ω
```

### 外部 NTC

```text
VTSX = ADC * 382uV/LSB
RTS = 10000 * VTSX / (3.3 - VTSX)
```

## BQ769 保护约束

| 保护 | 数据手册/教材信息 | 项目约束 |
| --- | --- | --- |
| SCD | 短路放电保护，比较 `SRP-SRN` | 阈值必须按 `5mΩ` 与实际电流能力重算 |
| OCD | 放电过流保护 | 教材 `100mV` 对应约 20A，需确认 MOS/电池是否允许 |
| OV | 单体过压 | 示例 `4.25V`，按电芯规格调整 |
| UV | 单体欠压 | 示例 `2.80V`，按电芯规格调整 |
| FET 恢复 | 故障后主机需清状态并重新使能 | 不能只写 `CHG_ON/DSG_ON` |
| CC_CFG | 建议上电写 `0x19` | 初始化固定动作 |

## MF52A103F3950 NTC

规格书给出的关键参数：

| 参数 | 值 |
| --- | --- |
| `R25` | `10kΩ ±1%` |
| `B25/50` | `3950K ±1%` |
| 工作温度 | `-55°C ~ 125°C` |
| 最大额定功率 | `50mW` |
| 时间常数 | 静止空气中 `<= 7s` |
| 耗散系数 | 静止空气中 `>= 2mW/°C` |

开发约束：

- 教材中“103AT”参数不能直接等同于本 NTC 的最终参数。
- 可先用 B=3950 的公式估算，再用规格书阻温表生成查表。
- 温度变化有热惯性，报警策略需要确认计数，不应单次采样触发。
- TS1 同时涉及唤醒链路，测温前要确认外部唤醒按键/电阻网络不会改变分压。

## CAN：TJA1050

网表确认：

```text
STM32 PA12 CAN_TX -> U57.1 TXD
STM32 PA11 CAN_RX -> U57.4 RXD
U57.7 CAN-H -> CN16.1
U57.6 CAN-L -> CN16.2
R38 = 120Ω
U57.3 = 5V
```

约束：

- TJA1050 是高速 CAN 收发器，逻辑侧由 MCU 控制，现场侧为差分 CANH/CANL。
- 终端电阻是否保留取决于板子在总线中的位置；两端终端总共应为两只 120Ω。
- `CAN_TX/CAN_RX` 对应 STM32F103 的 bxCAN 默认引脚。

## RS485：MAX13487

网表确认：

```text
STM32 PA2  -> 485_TX -> U54.4 DI
STM32 PA3  -> 485_RX -> U54.1 RO
U54.6 485A -> CN16.3
U54.7 485B -> CN16.4
R281 = 120Ω
```

约束：

- `MAX13487` 支持自动方向控制，可减少 DE/RE 控制脚需求。
- Modbus RTU 需要严格处理帧间隔、CRC16、地址和寄存器映射。
- 与 CAN 共用外部端子 `CN16`，接线文档必须避免用户混淆。

## LoRa：LLCC68

网表确认：

| LLCC68 信号 | MCU 网络 |
| --- | --- |
| `NSS` | `LORA_CS` |
| `SCK` | `LORA_SCK` |
| `MISO` | `LORA_MISO` |
| `MOSI` | `LORA_MOSI` |
| `NRESET` | `LORA_RST` |
| `BUSY` | `LORA_BUSY` |
| `DIO1/DIO2` | `DIO1/DIO2` |

约束：

- LoRa 发送前要检查 `BUSY`。
- RF 部分包含匹配网络、IPEX 与 433M 天线，不建议在未做射频验证前承诺远距离指标。
- LoRa 控制充放电必须置于本地安全策略之后。

## EEPROM：M24C02

用途建议：

- 设备地址。
- 通信参数。
- 保护阈值。
- 电池容量。
- 最近一次故障摘要。

写入约束：

- M24C02 容量小，适合保存少量配置，不适合高频日志。
- 必须做 `magic/version/CRC`。
- 参数写入要考虑页写延时和掉电中断。

## OLED

约束：

- OLED 与 BQ769 共用 I2C。
- OLED 刷屏不能阻塞 BQ769 周期采样。
- 显示文本使用中性项目名，不保留非技术来源标识。

## PCB 与采样布局约束

BQ769 手册强调：

- 高电流路径不要干扰采样输入和低电流地。
- 输入滤波电容和电源电容要有低寄生阻抗的公共地连接。
- `SRP/SRN` 是毫伏级测量，走线和地弹会直接影响电流读数。

固件侧虽然不能修 PCB，但必须在诊断中暴露：

- 原始 `CC_ADC`。
- 静态零点。
- 温度。
- 故障计数。
- 采样时间。

## 相关链接

- [[BMS-实板网表硬件资源整理]]
- [[BMS-需求规格说明]]
- [[BMS-教材实现链路整理]]
