# M1 BQ76920 驱动与采样链路 Bring-up

## Goal

把当前 BQ76920 stub 驱动替换为可在实板上 bring-up 的真实采样链路，使系统能够通过共享 I2C2 总线稳定读取 `VC1-VC5`、`BAT`、`CC`、`TS1` 和 `SYS_STAT`，并把可信工程值写入 `bms_snapshot_t`。

## User Value

M1 是后续保护控制、显示、CAN/Modbus 和 EEPROM 的硬前置。若 BQ76920 初始化、PEC、采样换算和错误路径不可信，后续所有上层功能都会建立在假数据上。

## Confirmed Facts

- 当前工程是 STM32F103C8T6，主链为 `cmake+gnu-arm`，CMake generator 为 Ninja。
- `.ioc` 和 CubeMX 生成代码已经启用 `I2C2`，`PB10=I2C2_SCL`、`PB11=I2C2_SDA`，句柄为 `hi2c2`。
- 实板网表确认 BQ76920、OLED、M24C02 共用同一 I2C 总线；软件必须集中互斥访问。
- 实板 AFE 是 `BQ7692003PWR`，5 串 BQ76920，7-bit I2C 地址 `0x08`，CRC/PEC 版本。
- 当前 `Board/board_pins.h` 还没有 I2C 句柄和 BQ/OLED/EEPROM 地址别名。
- 当前 `Board/board_config.h` 的 `BOARD_SHUNT_RESISTOR_MICRO_OHM` 是 `2000U` 占位；文档和方案均指向实板 `5mΩ = 5000uΩ`。
- 当前 `BSP/bsp_i2c.c` 只创建 mutex 并返回 `BMS_ERR_NOT_READY`，没有调用 HAL I2C。
- 当前 `Device/BQ769/bq76920.c` 是纯 stub。
- 当前已有 `Common/crc8.c/h`，实现 CRC-8 多项式 `0x07`、初值 `0x00`，可复用为 BQ769 PEC 基础。
- 当前 `bms_sample_service` 已有快照、故障锁存、保护评估、状态机推进逻辑，但仍按 BQ stub 失败路径工作。
- 当前 `BatteryTask` 周期为 200ms，尚未调用 `bq76920_init()`；`DiagTask` 尚未输出 BQ I2C/PEC 统计。
- 实板 NTC 是 `MF52A103F3950`，`R25=10kΩ`，`B25/50=3950K`；若 M1 宣称温度可信，不能按 B=3435 处理。
- 用户已确认 M1 不默认强制进入 SHIP 再唤醒；M1 采用 `wake/probe/SYS_STAT首读/配置/采样` 路径，SHIP 复位留作后续受控能力。

## Requirements

- BSP I2C
  - `bsp_i2c_init()` 幂等，成功创建 mutex 后返回 `BMS_OK`。
  - `bsp_i2c_read/write()` 使用 `hi2c2` 执行真实 HAL 阻塞收发，保留当前通用 `dev_addr + reg + data + timeout` 接口。
  - BSP 不感知 BQ PEC，不写死 BQ 地址；PEC 留给 BQ 寄存器层。
  - HAL timeout/busy/nack/error 必须映射为统一 `bms_error_t`。
- Board facts
  - `board_pins.h` 增加共享 I2C2 句柄和 BQ/OLED/EEPROM 7-bit 地址常量。
  - `board_config.h` 修正检流电阻为 `5000uΩ`，新增 NTC beta 换算所需常量时必须集中放在 Board 配置层。
- BQ 寄存器层
  - 新增 `bq76920_regs.h/c`，定义 M1 需要的寄存器、位定义、单/多字节读写原语和错误统计。
  - 写事务按 BQ769 PEC 规则追加 CRC；读事务校验每个返回数据字节对应的 PEC。
  - 统计 `total_xfer`、`crc_err_cnt`、`nack_err_cnt`、`timeout_cnt`，并向上层暴露只读接口。
- BQ 业务驱动
  - 实现 `bq76920_init()`：唤醒/探测、首读状态、写 `CC_CFG=0x19`、配置 ADC/外部 TS1/CC、读取校准、清理启动期状态。
  - M1 默认不得在初始化时强制写 SHIP 控制位；若实现 SHIP 相关接口，必须为未默认启用的受控路径。
  - 实现 `bq76920_read_sample()`：读取并换算单体电压、总压、电流、TS1 温度、`SYS_STAT`、`SYS_CTRL2` FET 位。
  - 实现 `bq76920_set_chg()`、`bq76920_set_dsg()`、`bq76920_clear_faults()`，M1 默认不主动打开 CHG/DSG。
  - 保留 BQ 原始故障状态向 service 层映射的能力。
- Service/App 集成
  - `bms_sample_service_step()` 使用真数据路径；通信失败统一标记 `BMS_FAULT_AFE_COMM`、`valid=false`。
  - `SYS_STAT` 中 OV/UV/OCD/SCD/DEVICE_XREADY 等硬件状态需要映射到 `fault_flags`，不能只依赖软件阈值。
  - `BatteryTask` 启动时执行一次 `bq76920_init()` 并记录结果；失败后继续周期运行，让快照体现通信故障。
  - `DiagTask` 周期输出 BQ 传输统计，便于联调定位 CRC/NACK/TIMEOUT。
- Test/verification
  - 新增 PC 侧 CRC/PEC 最小单测或等价 host test，至少覆盖 3 组黄金向量。
  - 工程构建必须通过当前 CMake+GNU Arm 主链。
  - 实板验收必须保留串口日志和万用表/负载比对口径。

## Acceptance Criteria

- [ ] M1-00：启动日志能区分 `wake/probe/sys_stat first read` 成功、NACK、timeout、CRC 错。
- [ ] M1-01：I2C2 通路可用，读 BQ76920 寄存器有响应或输出明确错误码。
- [ ] M1-02：CRC8/PEC 生效，错误 PEC 可被识别并累计 `crc_err_cnt`。
- [ ] M1-03：启动日志打印 `ADCGAIN/ADCOFFSET`，换算后的 gain 在合理范围内。
- [ ] M1-04：`VC1-VC5` 可读，和万用表逐节比对误差可解释。
- [ ] M1-05：`pack_mv` 可读，和电池包总压/单体求和比对误差可解释。
- [ ] M1-06：空载 60s 电流零点稳定，偏移记录清楚。
- [ ] M1-07：加载/充电场景下电流方向和幅值符合项目定义。
- [ ] M1-08：TS1 温度按 MF52A103F3950 / B=3950 换算，室温和手温扰动变化合理。
- [ ] M1-09：`SYS_STAT` 原始值可读，OV/UV/OCD/SCD/DEVICE_XREADY 等位可映射到快照故障。
- [ ] M1-10：`bms_snapshot_t` 含时间戳、有效位、故障位、CHG/DSG 状态，通信失败时快照无效且故障可见。
- [ ] 固件通过当前 CMake+GNU Arm 构建，新增文件已显式接入 CMake。

## Out Of Scope

- 不做 OLED 真数据显示。
- 不做 EEPROM 参数保存。
- 不做 CAN/Modbus 控制闭环。
- 不做 CHG/DSG 带负载实测，接口可实现但默认不主动打开。
- 不做完整保护阈值重算和生产级参数持久化。
- 不做 ALERT 中断闭环；M1 允许轮询 `SYS_STAT`。
- 不做默认强制 SHIP 复位；SHIP 进入/恢复策略后续单独验证。

## Resolved Decisions

- M1 初始化策略：不默认强制 SHIP。先验证 wake/probe/SYS_STAT 首读/配置/采样链路，避免因 TS1/唤醒链路未验证导致 AFE 进入不可通信状态。
