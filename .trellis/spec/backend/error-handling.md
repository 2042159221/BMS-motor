# Error Handling

> How errors are handled in this project.

---

## Overview

<!--
Document your project's error handling conventions here.

Questions to answer:
- What error types do you define?
- How are errors propagated?
- How are errors logged?
- How are errors returned to clients?
-->

(To be filled by the team)

---

## Error Types

<!-- Custom error classes/types -->

(To be filled by the team)

---

## Error Handling Patterns

<!-- Try-catch patterns, error propagation -->

(To be filled by the team)

---

## API Error Responses

<!-- Standard error response format -->

(To be filled by the team)

---

## Common Mistakes

<!-- Error handling mistakes your team has made -->

(To be filled by the team)

## Scenario: STM32 Shared I2C BQ76920 Sampling Chain

### 1. Scope / Trigger

- Trigger: Any change that reads BQ76920 data over the board shared I2C bus, updates the BQ register layer, or maps AFE communication/state into the BMS service snapshot.
- Boundary: `BSP/bsp_i2c` owns HAL I2C calls and bus mutexing; `Device/BQ769/bq76920_regs` owns BQ PEC and transfer statistics; `Device/BQ769/bq76920` owns chip init and engineering-unit conversion; `Service/bms_sample_service` owns `bms_snapshot_t` validity and fault mapping.

### 2. Signatures

- `bms_error_t bsp_i2c_init(void)`
- `bms_error_t bsp_i2c_is_ready(uint8_t dev_addr_7b, uint32_t timeout_ms)`
- `bms_error_t bsp_i2c_write(uint8_t dev_addr_7b, uint8_t reg, const uint8_t *data, uint16_t len, uint32_t timeout_ms)`
- `bms_error_t bsp_i2c_read(uint8_t dev_addr_7b, uint8_t reg, uint8_t *data, uint16_t len, uint32_t timeout_ms)`
- `bms_error_t bq_reg_read8(uint8_t reg, uint8_t *value)`
- `bms_error_t bq_reg_read_n(uint8_t reg, uint8_t *data, uint16_t len)`
- `bms_error_t bq_reg_write8(uint8_t reg, uint8_t value)`
- `bms_error_t bq76920_init(void)`
- `bms_error_t bq76920_read_sample(bq76920_sample_t *sample)`
- `void bq76920_get_stats(bq76920_stats_t *stats)`

### 3. Contracts

- Board I2C addresses are stored as 7-bit values in `Board/board_pins.h`; BSP shifts to the HAL wire address internally.
- BSP functions are device-agnostic and must not include BQ PEC rules or BQ register names.
- BQ writes append PEC computed over `addr_w, reg, data`.
- BQ single reads validate PEC over `addr_r, data`.
- BQ multi-byte reads validate the first byte with `addr_r, data0`, then each following byte with `dataN`.
- Communication failures produce `valid=false` snapshots and set `BMS_FAULT_AFE_COMM`; raw BQ `SYS_STAT` bits are also mapped by the service layer.

### 4. Validation & Error Matrix

- HAL timeout -> `BMS_ERR_TIMEOUT`, increment BQ timeout statistics when surfaced through BQ register access.
- HAL busy -> `BMS_ERR_BUSY`.
- HAL ACK failure/NACK -> `BMS_ERR_NACK`, increment BQ NACK statistics when surfaced through BQ register access.
- HAL generic error -> `BMS_ERR_HW`.
- BQ PEC mismatch -> `BMS_ERR_CRC`, increment `crc_err_cnt`, reject the sample.
- Null output pointer -> `BMS_ERR_PARAM`, do not touch hardware.
- I2C mutex unavailable or BSP not initialized -> `BMS_ERR_NOT_READY` or timeout according to the call site.

### 5. Good/Base/Bad Cases

- Good: `BatteryTask` calls `bq76920_init()` once, then keeps periodic sampling alive even if init failed so AFE communication faults remain observable.
- Base: BQ address responds, PEC validates, sample conversion populates cells, pack, current, TS1, `SYS_STAT`, and FET state before service mapping.
- Bad: A task directly calls `HAL_I2C_*`, bypasses `bsp_i2c`, or treats a CRC/NACK/TIMEOUT sample as valid engineering data.

### 6. Tests Required

- Host PEC test: cover BQ write PEC, single-read PEC, and block-read per-byte PEC vectors.
- Firmware build: compile through the active STM32 CMake+GNU Arm flow after adding any new production source.
- Static inspection: confirm `HAL_I2C_*` is used only in BSP outside CubeMX/HAL generated files.
- Hardware validation: capture startup log, first `SYS_STAT`, BQ transfer statistics, and meter/load comparison for M1 acceptance.

### 7. Wrong vs Correct

#### Wrong

```c
HAL_I2C_Master_Transmit(&hi2c2, BOARD_BQ76920_I2C_ADDR_7B << 1, buf, len, timeout);
snap.valid = true;
```

#### Correct

```c
bms_error_t err = bq76920_read_sample(&sample);
if (err != BMS_OK) {
    fault_flags |= BMS_FAULT_AFE_COMM;
    valid = false;
}
```
