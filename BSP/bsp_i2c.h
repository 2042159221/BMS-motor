/**
 * @file    bsp_i2c.h
 * @brief   I2C Port：BQ76920 / OLED / EEPROM 共线时的唯一入口。
 *
 * 当前实现：I2C2/PB10/PB11 真实 HAL 阻塞传输，带 FreeRTOS mutex 与超时。
 * PEC/CRC 不在 BSP 层处理，由具体器件驱动负责。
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

bms_error_t bsp_i2c_probe(uint8_t dev_addr, uint32_t trials, uint32_t timeout_ms);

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
