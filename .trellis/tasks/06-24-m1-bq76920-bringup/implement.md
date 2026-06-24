# Implement Plan: M1 BQ76920 Bring-up

## Pre-Implementation Gate

- [x] User resolved the SHIP-reset scope decision: M1 does not default-force SHIP.
- [x] Run `trellis-before-dev` before editing production code.
- [x] Re-check dirty worktree and avoid reverting unrelated existing changes.

## Ordered Checklist

1. Board facts
   - [x] Update `Board/board_pins.h` to include `i2c.h` and define shared I2C2 handle plus device addresses.
   - [x] Update `Board/board_config.h` to `BOARD_SHUNT_RESISTOR_MICRO_OHM = 5000U`.
   - [x] Add NTC constants only if the temperature conversion implementation needs them.

2. BSP I2C
   - [x] Rewrite `BSP/bsp_i2c.c` to return `BMS_OK` after mutex init.
   - [x] Implement write as one transmit of `reg + data`.
   - [x] Implement read as transmit register address then receive data.
   - [x] Map `HAL_TIMEOUT` to `BMS_ERR_TIMEOUT`, `HAL_BUSY` to `BMS_ERR_BUSY`, HAL error/NACK to `BMS_ERR_NACK` or `BMS_ERR_HW`.
   - [x] Protect all transfers with the existing mutex and timeout.

3. PEC/register layer
   - [x] Add `Device/BQ769/bq76920_regs.h`.
   - [x] Add `Device/BQ769/bq76920_regs.c`.
   - [x] Implement `bq_reg_read8`, `bq_reg_read_n`, `bq_reg_write8`.
   - [x] Implement stats getter.
   - [x] Add `bq76920_regs.c` to `cmake/user/CMakeLists.txt`.

4. Host CRC/PEC verification
   - [x] Add minimal host test source for CRC/PEC golden vectors.
   - [x] Do not add a CMake test target because the active presets are cross-compiled embedded presets.
   - [x] Add a standalone host compile command in `implement.md` check notes and run it.

5. BQ business driver
   - [x] Update `Device/BQ769/bq76920.h` with stats exposure if the public API needs it.
   - [x] Rewrite `Device/BQ769/bq76920.c`.
   - [x] Implement wake/probe/init/config/calibration/readback without default-forcing SHIP.
   - [x] Implement sample conversion for cells, pack, current, TS1 temperature and FET states.
   - [x] Implement `set_chg`, `set_dsg`, `clear_faults`.

6. Service integration
   - [x] Update `Service/bms_sample_service.c` comments and error path.
   - [x] Map BQ `SYS_STAT` fault bits to `bms_fault_flags_t`.
   - [x] Ensure invalid samples do not feed false voltage/temperature values into Domain protection.

7. App diagnostics
   - [x] Update `App/task_battery.c` to call `bq76920_init()` once before the sampling loop.
   - [x] Keep task alive if init fails.
   - [x] Update `App/task_diag.c` to print BQ stats.

8. Build and static verification
   - [x] Run STM32 environment probe.
   - [x] Run host CRC/PEC test.
   - [x] Run CMake+GNU Arm build through the project wrapper.
   - [x] Inspect warnings related to integer conversion, printf format, and unused code.

9. Hardware validation notes
   - [ ] Flash only after build passes and user asks for or approves hardware test.
   - [ ] Capture serial startup log.
   - [ ] Record M1-01 through M1-10 measurements.

## Validation Commands

```bash
python3 .codex/skills/stm32-env-detect/scripts/stm32_env_cli.py probe --workspace . --pretty
```

```bash
python3 .codex/skills/stm32-compile/scripts/cmake_build.py --workspace . --pretty
```

```bash
cc -ICommon tests/test_crc8_pec.c Common/crc8.c -o /tmp/test_crc8_pec
/tmp/test_crc8_pec
```

## Risky Files

- `BSP/bsp_i2c.c`
- `Device/BQ769/bq76920.c`
- `Device/BQ769/bq76920_regs.c`
- `Service/bms_sample_service.c`
- `App/task_battery.c`
- `cmake/user/CMakeLists.txt`

## Review Gates

- [ ] No production code directly calls `HAL_I2C_*` outside BSP.
- [ ] BSP is still device-agnostic and does not mention BQ-specific PEC.
- [ ] BQ PEC logic is centralized in `bq76920_regs.c`.
- [ ] BQ business layer does not own `bms_snapshot_t`.
- [ ] Service layer remains the only writer of `s_snap`.
- [ ] CMake source list includes every new production source.
- [ ] `bsp_log_write()` is not used as printf.

## Rollback Points

- After BSP I2C rewrite: build should still pass even before BQ driver is complete.
- After PEC/register layer: host test should pass before business driver depends on it.
- After service/app integration: build and static inspection must pass before hardware flashing.
