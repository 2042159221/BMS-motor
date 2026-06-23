/**
 * @file    bsp_i2c.h
 * @brief   I2C Port：BQ76920 / OLED / EEPROM 共线时的唯一入口。
 *
 * 阶段 1 状态：CubeMX 未启用 I2C，本接口仍为占位。
 * 初始化会建立互斥体，但返回 BMS_ERR_NOT_READY；真正启用 I2C 后再切到 BMS_OK。
 * 启用 I2C 后只需在 .c 中替换为 HAL_I2C_*。
 */
#ifndef BSP_I2C_H
#define BSP_I2C_H

#include <stdint.h>
#include <stddef.h>
#include "bms_error.h"

#ifdef __cplusplus
extern "C" {
#endif

bms_error_t bsp_i2c_init(void);

/* 通用读写：dev_addr 为 7-bit 地址；reg 仅在 reg_len > 0 时有效 */
bms_error_t bsp_i2c_write(uint8_t dev_addr,
                          const uint8_t *reg, size_t reg_len,
                          const uint8_t *data, size_t data_len,
                          uint32_t timeout_ms);

bms_error_t bsp_i2c_read(uint8_t dev_addr,
                         const uint8_t *reg, size_t reg_len,
                         uint8_t *data, size_t data_len,
                         uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif /* BSP_I2C_H */
