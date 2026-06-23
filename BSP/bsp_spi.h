/**
 * @file    bsp_spi.h
 * @brief   SPI Port：阶段 1 占位，CubeMX 启用 SPI1 后替换。
 */
#ifndef BSP_SPI_H
#define BSP_SPI_H

#include <stdint.h>
#include <stddef.h>
#include "bms_error.h"

#ifdef __cplusplus
extern "C" {
#endif

bms_error_t bsp_spi_init(void);
bms_error_t bsp_spi_xfer(const uint8_t *tx, uint8_t *rx, size_t len, uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif /* BSP_SPI_H */
