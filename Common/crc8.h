/**
 * @file crc8.h
 * @brief CRC-8/ATM 兼容计算（BQ76920 PEC 兼容多项式 0x07，初值 0x00）。
 */
#ifndef BMS_CRC8_H
#define BMS_CRC8_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

uint8_t crc8_calc(const uint8_t *data, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* BMS_CRC8_H */
