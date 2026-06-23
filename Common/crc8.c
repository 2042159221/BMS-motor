/**
 * @file crc8.c
 * @brief BQ76920 PEC 兼容的 CRC-8 实现（多项式 0x07，初值 0x00，不反射，不异或）。
 */
#include "crc8.h"

uint8_t crc8_calc(const uint8_t *data, size_t len)
{
    uint8_t crc = 0x00;
    for (size_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (int b = 0; b < 8; ++b) {
            crc = (crc & 0x80U) ? (uint8_t)((crc << 1) ^ 0x07U)
                                : (uint8_t)(crc << 1);
        }
    }
    return crc;
}
