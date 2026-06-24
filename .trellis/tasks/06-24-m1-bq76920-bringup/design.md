# Design: M1 BQ76920 驱动与采样链路

## Boundary Map

```text
CubeMX HAL/I2C2
  -> BSP/bsp_i2c
  -> Device/BQ769/bq76920_regs
  -> Device/BQ769/bq76920
  -> Service/bms_sample_service
  -> Domain protection/fault/state
  -> App task_battery/task_diag
```

## Layer Responsibilities

- `Board`
  - 只登记硬件事实：共享 I2C2 句柄、7-bit 设备地址、5S、5mΩ、NTC 参数。
  - 不包含寄存器语义和业务逻辑。
- `BSP`
  - 只负责共享 I2C 总线互斥、超时和 HAL 错误映射。
  - 不知道 BQ76920，也不计算 PEC。
  - 当前项目只有一条共享 I2C 总线，保留现有 `bsp_i2c_read/write(dev_addr, reg, data...)` API，内部引用 `BOARD_I2C_SHARED_HANDLE` 或等价别名，避免写成 BQ 专用。
- `Device/BQ769/bq76920_regs`
  - 只负责 BQ76920 寄存器地址、位定义、PEC 读写、传输统计。
  - 不解释“过压/欠压是否应该触发系统故障”，只暴露原始寄存器结果和错误码。
- `Device/BQ769/bq76920`
  - 负责芯片初始化、校准缓存、采样换算、FET 位读改写、清故障。
  - 对外输出 `bq76920_sample_t`，单位符合 `fixed_point.h`。
- `Service`
  - 调用 `bq76920_read_sample()`，将通信错误、SYS_STAT 和软件保护结果归一化为 `bms_snapshot_t`。
  - 继续保持快照为唯一跨任务读取入口。
- `Domain`
  - 保持现有纯函数边界；M1 不把寄存器访问下沉到 Domain。
- `App`
  - `BatteryTask` 负责启动期一次性 BQ 初始化和 200ms 周期采样。
  - `DiagTask` 负责周期打印 BQ 统计。

## Data Flow

```text
BatteryTask 200ms
  -> bms_sample_service_step()
    -> bq76920_read_sample()
      -> bq_reg_read_n/read8()
        -> bsp_i2c_read/write()
          -> HAL_I2C_Master_Transmit/Receive(hi2c2)
    -> map SYS_STAT + bms_protection_evaluate()
    -> bms_fault_update()
    -> bms_state_machine_next()
    -> s_snap = local
```

失败路径：

```text
NACK / TIMEOUT / CRC / NOT_READY
  -> bq stats++
  -> bms_sample_service: valid=false, fault_flags contains BMS_FAULT_AFE_COMM
  -> state machine enters/remains FAULT
```

## Register And PEC Contract

- BQ76920 7-bit 地址固定为 `0x08`。
- HAL 传入地址使用 `addr_7b << 1`。
- 写单寄存器：
  - I2C payload：`reg, data, pec`
  - PEC input：`addr_w, reg, data`
- 读单寄存器：
  - 写寄存器地址后读回 `data, pec`
  - PEC input：`addr_r, data`
- 多字节读：
  - BQ 返回 `data0, pec0, data1, pec1...`
  - 每个 data 后校验对应 PEC。
  - 首字节 PEC input：`addr_r, data0`。
  - 后续字节 PEC input：单个 `dataN`。
  - 该规则来自 TI BQ76920 数据手册 8.3.1.1.5：read CRC after second start uses slave address and data byte; subsequent block-read CRC uses data byte only。

## Sampling Conversion Contract

- `cell_mv[i] = raw14 * gain_uV_per_lsb / 1000 + offset_mV`
- `pack_mv = 4 * raw14 * gain_uV_per_lsb / 1000 + BOARD_CELL_COUNT * offset_mV`
- `current_ma = raw16_signed * 8440 / BOARD_SHUNT_RESISTOR_MICRO_OHM`
  - `8440nV / 1uΩ = 8.44mA` in integer unit algebra; with `5mΩ` this is `1.688mA/LSB`。
- `temp_dc`
  - `v_ts_mv = raw14 * 382 / 1000`
  - `r_ntc = R25 * v_ts / (3300 - v_ts)`
  - beta formula with `B=3950K` and `R25=10kΩ`
  - clamp invalid divider ranges and return `BMS_ERR_HW` or mark sample invalid if TS reading is impossible.

## Initialization Strategy

M1 minimum safe sequence:

1. Drive wake GPIO high for at least 2ms, then release according to board wiring requirement.
2. Probe BQ address through a harmless register read, preferably `SYS_STAT`.
3. Log first `SYS_STAT` before clearing; this captures persistent AFE state across MCU resets.
4. Write `CC_CFG=0x19` and read back.
5. Configure `SYS_CTRL1` with ADC enabled and external TS1 selected.
6. Configure `SYS_CTRL2` with CC enabled and CHG/DSG off by default.
7. Read `ADCGAIN1/ADCGAIN2/ADCOFFSET` and cache calibration.
8. Clear expected startup `SYS_STAT` bits only after logging.

Resolved M1 scope: do not force SHIP before every initialization. SHIP reset is intentionally left out of the default bring-up path because a failed TS1/wake path can make the AFE disappear from I2C and block all later validation. The driver may expose a future controlled SHIP path, but M1 startup uses wake/probe/first-status-read as the safe diagnostic path.

## Error And Observability Design

- `bq76920_stats_t`
  - `total_xfer`
  - `crc_err_cnt`
  - `nack_err_cnt`
  - `timeout_cnt`
- `DiagTask` prints compact stats every 5s with existing heap line or adjacent log line.
- Startup log uses `snprintf` + `bsp_log_write_n()` because current `bsp_log_write()` is not printf-style.
- BQ init failure does not kill `BatteryTask`; periodic sample failures keep `BMS_FAULT_AFE_COMM` observable.

## Build Integration

- Add `Device/BQ769/bq76920_regs.c` explicitly to `cmake/user/CMakeLists.txt`.
- Add a host-side test target for PEC/CRC if practical without disturbing embedded target.
- Run build through `stm32-compile` CMake wrapper:
  - `python3 .codex/skills/stm32-compile/scripts/cmake_build.py --workspace . --pretty`

## Compatibility Notes

- `bsp_i2c.h` API should remain compatible with existing OLED code.
- OLED backend is currently guarded by `BMS_OLED_BACKEND_ENABLED`; M1 must not require OLED to be enabled.
- Existing dirty/generated CubeMX files must not be reverted.
- Generated `Core/*` files should only be changed through CubeMX or minimal USER CODE-safe changes; M1 currently does not need to hand-edit generated I2C code.

## Rollback Shape

- If BQ driver breaks build, rollback should be limited to:
  - new `bq76920_regs.*`
  - modified `bq76920.*`
  - modified `bsp_i2c.*`
  - modified `board_pins.h`, `board_config.h`
  - modified `bms_sample_service.c`, `task_battery.c`, `task_diag.c`
  - `cmake/user/CMakeLists.txt`
- Do not revert unrelated existing `.ioc`, docs, `.trellis`, or CubeMX changes that predate this task.
