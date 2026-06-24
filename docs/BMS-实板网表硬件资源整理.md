---
title: BMS-实板网表硬件资源整理
tags:
  - project
  - embedded
  - bms
  - hardware
  - netlist
created: 2026-06-14
type: project
summary: 以 BMS 控制板 TEL 网表为准整理 STM32、BQ769、采样、电源、OLED、CAN、RS485、LoRa、EEPROM 和调试资源。
source:
  - raw/BMS/Netlist_BMS控制板_2026-06-13.tel
---

# BMS-实板网表硬件资源整理

## 结论

本页是 BMS 控制板硬件资源的主要入口。硬件资源以 TEL 网表为准，原理图 PDF 只用于辅助理解页面结构，不用于反推引脚。

板级核心资源如下：

- 主控：`U9 = STM32F103C8T6`，LQFP-48。
- 电池监控 AFE：`U63 = BQ7692003PWR`，TSSOP-20，适用于 3-5 串电池。
- 电池：5 串 18650 结构，网表中出现 `BT1`、`BT2`、`BT4`、`CELL1-CELL4`、`GNDB`、`VBAT+`。
- 电流检测：`U61 = 5mΩ` 检流电阻，连接 `SRP/SRN` 采样链路。
- 温度：`R279 = MF52A103F3950` 10K NTC，接 `TSI`。
- 显示：`U14 = 0.96 OLED`，I2C 总线。
- 存储：`U3 = M24C02`，I2C EEPROM。
- 通信：`U57 = TJA1050` CAN，`U54 = MAX13487EESA` RS485，`U10 = LLCC68` LoRa。
- 电源：`U1 = MT2492` 降压，`Q19 = AMS1117-3.3V`，板上有 `12V`、`5V`、`+3.3V`、`VBAT+`。

## MCU 引脚资源表

| U9 脚号 | STM32F103C8T6 引脚 | 网表网络 | 实板用途 | 固件关注点 |
| --- | --- | --- | --- | --- |
| 5 | `PD0/OSC_IN` | `$2N13390` | 8MHz 晶振输入 | HSE |
| 6 | `PD1/OSC_OUT` | `$2N12935` | 8MHz 晶振输出 | HSE |
| 7 | `NRST` | `NRST` | 复位按键/RC | 下载和运行复位 |
| 8/23/35/47 | `VSS/VSSA` | `GND` | MCU 地 | 模拟噪声与地回路 |
| 9/24/36/48 | `VDDA/VDD` | `+3.3V` | MCU 电源 | 3.3V 稳定性 |
| 12 | `PA2` | `485_TX` | RS485 发送 | 接 `MAX13487` DI |
| 13 | `PA3` | `485_RX` | RS485 接收 | 接 `MAX13487` RO |
| 14 | `PA4` | `LORA_CS` | LoRa SPI 片选 | SPI1 NSS 软件控制 |
| 15 | `PA5` | `LORA_SCK` | LoRa SPI 时钟 | SPI1 SCK |
| 16 | `PA6` | `LORA_MISO` | LoRa SPI MISO | SPI1 MISO |
| 17 | `PA7` | `LORA_MOSI` | LoRa SPI MOSI | SPI1 MOSI |
| 18 | `PB0` | `LORA_RST` | LoRa 复位 | 上电时序 |
| 19 | `PB1` | `LORA_BUSY` | LoRa Busy | 发送前轮询/中断 |
| 21 | `PB10` | `SCL` | I2C2 SCL | BQ769、OLED、EEPROM 共线 |
| 22 | `PB11` | `SDA` | I2C2 SDA | 需要总线仲裁和超时恢复 |
| 25 | `PB12` | `ALERT` | BQ769 告警 | 建议外部中断或轮询结合 |
| 30 | `PA9` | `UART1_TX` | 调试串口 TX | P2 排针引出 |
| 31 | `PA10` | `UART1_RX` | 调试串口 RX | P2 排针引出 |
| 32 | `PA11` | `CAN_RX` | CAN 接收 | 接 `TJA1050` RXD |
| 33 | `PA12` | `CAN_TX` | CAN 发送 | 接 `TJA1050` TXD |
| 34 | `PA13` | `SWDIO` | SWD 数据 | 下载调试保留 |
| 37 | `PA14` | `SWCLK` | SWD 时钟 | 下载调试保留 |
| 38 | `PA15` | `WAKEUP` | BQ769 唤醒/TSI 辅助链路 | JTAG 复用脚，需关闭 JTAG 保留 SWD |
| 42 | `PB6` | `LED0` | 状态 LED | 与 I2C1 默认 SCL 复用，当前用于 LED |
| 43 | `PB7` | `LED1` | 状态 LED | 与 I2C1 默认 SDA 复用，当前用于 LED |
| 44 | `BOOT0` | `$2N38176` | 启动模式 | 确认下拉状态 |
| 45 | `PB8` | `LED2` | 状态 LED | GPIO 输出 |
| 46 | `PB9` | `LED3` | 状态 LED | GPIO 输出 |

## I2C 总线

`SCL/SDA` 连接到三个关键器件：

| 器件 | 位号 | SCL | SDA | 说明 |
| --- | --- | --- | --- | --- |
| EEPROM | `U3 = M24C02-WMN6TP` | `U3.6` | `U3.5` | 可用于参数保存 |
| OLED | `U14 = 0.96 OLED` | `U14.18` | `U14.19/U14.20` | 屏幕显示 |
| AFE | `U63 = BQ7692003PWR` | `U63.5` | `U63.4` | 电池监控核心 |

`R289/R290` 与 `+3.3V` 相关，承担 I2C 上拉角色。由于三类器件共用同一总线，软件层必须统一管理 I2C 访问，避免 OLED 刷新和 BQ769 读写互相打断。

## BQ7692003PWR 连接

按 BQ76920 TSSOP-20 引脚语义整理：

| U63 引脚 | 功能 | 网表网络 | 项目含义 |
| --- | --- | --- | --- |
| 1 | `DSG` | `DSG` | 放电 FET 驱动链路 |
| 2 | `CHG` | `CHG` | 充电 FET 驱动链路 |
| 3 | `VSS` | `GNDB` | 电池侧地 |
| 4 | `SDA` | `SDA` | I2C 数据 |
| 5 | `SCL` | `SCL` | I2C 时钟 |
| 6 | `TS1` | `TSI` | NTC/唤醒相关输入 |
| 7 | `CAP1` | `$10N30268` | 内部稳压电容 |
| 8 | `REGOUT` | `$10N30229` | AFE LDO 输出相关 |
| 9/10 | `REGSRC/BAT` | `$10N42770` | 电池侧供电输入 |
| 12-17 | `VC5-VC0` | 多个中间网络 | 5 串单体电压检测链路 |
| 18 | `SRP` | `SRP` | 电流检测正端 |
| 19 | `SRN` | `SRN` | 电流检测负端 |
| 20 | `ALERT` | `ALERT` | 告警/中断 |

注意：实板使用的是 `BQ7692003PWR`，不是 6-10 串的 BQ76930。原始 PDF 是 BQ769x0 家族手册，固件配置必须按 BQ76920/5S 版本处理。

## 电池与采样链路

网表中可见 5 串电池座与采样保护网络：

| 网络 | 连接摘要 | 开发含义 |
| --- | --- | --- |
| `GNDB` | `BT1.4`、`U63.3`、`U61.1` 等 | 电池侧低端地 |
| `CELL1` | `BT1.2/BT1.3`、`Q14`、`R231/R251` 等 | 第 1 节节点 |
| `CELL2` | `BT1.1`、`BT2.4`、`Q13`、`R227/R250` 等 | 第 2 节节点 |
| `CELL3` | `BT2.2/BT2.3`、`Q12`、`R223/R249` 等 | 第 3 节节点 |
| `CELL4` | `BT2.1`、`BT4.1`、`Q11`、`R219/R248` 等 | 第 4 节节点 |
| 顶端节点 | `BT4.2`、`R215/R247`、`SW17.2` | 第 5 节/电池组高端相关 |
| `SRP/SRN` | `U61=5mΩ` 两端、`BAV99` 保护、滤波电容 | 库仑计数器电流采样 |

采样链路中有 `1kΩ/10kΩ/28.7Ω/220nF/TVS/二极管` 等保护与滤波器件。Bring-up 时不要只看寄存器值，应同时测量：

- 每节电池真实电压。
- `VCx-VCx-1` 输入差分。
- `SRP-SRN` 在静态与负载下的毫伏级变化。
- `ALERT` 是否因配置、故障或 CRC 错误被拉起。

## 温度与唤醒

`TSI` 网络连接：

```text
U63.6 TS1
R279 = MF52A103F3950 10K NTC
SW16.2
D23 / R258 相关唤醒链路
```

这意味着 TS1 同时承担温度测量和 SHIP 模式唤醒相关语义。软件设计不能把温度采样、唤醒脉冲和按键状态混为一个普通 GPIO。

## 充放电与电流路径

网表显示：

- `DSG` 连接 `Q7` 和 `R273`。
- `CHG` 连接 `Q9`。
- `Q7/Q8 = HY3210B`，属于功率 MOS 链路。
- `Q9 = BSS84`，参与充电路径控制。
- `U61 = 5mΩ` 检流电阻位于 `GNDB` 与电池侧电流路径之间。

教材注释中 `DSG_ON/CHG_ON` 曾出现中文语义混写。正式文档和代码必须以芯片手册、网表路径和实测为准：

```text
DSG -> Discharge FET driver
CHG -> Charge FET driver
```

## 通信接口

| 功能 | MCU 网络 | 收发器 | 外部接口 | 网表要点 |
| --- | --- | --- | --- | --- |
| CAN RX/TX | `CAN_RX/CAN_TX` = `PA11/PA12` | `U57 = TJA1050T` | `CN16.1 CAN-H`、`CN16.2 CAN-L` | `R38 = 120Ω` 终端 |
| RS485 RX/TX | `485_RX/485_TX` = `PA3/PA2` | `U54 = MAX13487EESA` | `CN16.3 485A`、`CN16.4 485B` | `R281 = 120Ω` 终端 |
| LoRa | SPI1 + `LORA_RST/BUSY` | `U10 = LLCC68` | `U56 IPEX`、`AT2 433M` | 配套 RF switch `U11 = PE4259` |
| UART/SWD | `PA9/PA10/PA13/PA14` | 排针 `P2` | 调试下载 | `P2.3 SWDIO`、`P2.5 SWCLK`、`P2.6 TX`、`P2.4 RX` |

## 电源资源

| 网络 | 连接摘要 | 用途 |
| --- | --- | --- |
| `VBAT+` | `U17.1`、`D1`、`D5`、`D20`、`SW17.3` | 电池包/高压输入侧 |
| `12V` | `CN16.6`、`D22`、`U1.5` | 外部 12V 或降压输入链路 |
| `5V` | `U57.3`、`Q19.3`、`TP4` | CAN 收发器和 3.3V LDO 输入 |
| `+3.3V` | `U9`、`U10`、`U14`、`U54`、`U3`、`TP3` | MCU、LoRa、OLED、EEPROM、RS485 逻辑 |
| `GND/GNDB` | 数字地与电池侧地分别出现 | 采样与通信地需要按实板确认连接关系 |

## 板级 Mermaid 复现

```mermaid
flowchart LR
    Pack[5S 18650 电池组] --> AFE[BQ7692003PWR AFE]
    Sense[5mR 检流电阻] --> AFE
    NTC[MF52 10K NTC] --> AFE
    AFE <-->|I2C + CRC| MCU[STM32F103C8T6]
    EEPROM[M24C02 EEPROM] <-->|I2C| MCU
    OLED[0.96 OLED] <-->|I2C| MCU
    MCU -->|CHG/DSG 通过 AFE| FET[充放电 MOS 链路]
    MCU <-->|CAN_TX/CAN_RX| CAN[TJA1050 + CANH/CANL]
    MCU <-->|485_TX/485_RX| RS485[MAX13487 + 485A/485B]
    MCU <-->|SPI1 + GPIO| LORA[LLCC68 LoRa]
    MCU <-->|UART/SWD| Debug[P2 调试排针]
```

## 固件开发提示

- `board_pins.h` 应优先从本页生成，不要从 PDF 图片或教材截图反推。
- I2C 驱动要支持设备级互斥、超时、总线恢复和 CRC 错误统计。
- BQ769 采样结果要同时保留原始寄存器值、换算值、时间戳和有效标志。
- 充放电控制必须先实现“禁止输出默认态”，再开放上位机或 CAN 控制。
- CAN/RS485/LoRa 不宜同时作为第一阶段功能，建议先完成 CAN 本地控制闭环。

## 相关链接

- [[BMS-需求规格说明]]
- [[BMS-芯片资料与接口约束]]
- [[BMS-教材实现链路整理]]
- [[BMS-CAN通信串讲与项目应用]]
