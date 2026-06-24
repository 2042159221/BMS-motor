/**
 * @file bq76920_regs.h
 * @brief BQ76920 register map and PEC-protected register access.
 */
#ifndef DEVICE_BQ76920_REGS_H
#define DEVICE_BQ76920_REGS_H

#include <stddef.h>
#include <stdint.h>
#include "bms_error.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Configuration/status registers */
#define BQ_REG_SYS_STAT      0x00U
#define BQ_REG_CELLBAL1      0x01U
#define BQ_REG_SYS_CTRL1     0x04U
#define BQ_REG_SYS_CTRL2     0x05U
#define BQ_REG_PROTECT1      0x06U
#define BQ_REG_PROTECT2      0x07U
#define BQ_REG_PROTECT3      0x08U
#define BQ_REG_OV_TRIP       0x09U
#define BQ_REG_UV_TRIP       0x0AU
#define BQ_REG_CC_CFG        0x0BU

/* Measurement registers */
#define BQ_REG_VC1_HI        0x0CU
#define BQ_REG_BAT_HI        0x2AU
#define BQ_REG_TS1_HI        0x2CU
#define BQ_REG_CC_HI         0x32U

/* Calibration registers */
#define BQ_REG_ADCGAIN1      0x50U
#define BQ_REG_ADCOFFSET     0x51U
#define BQ_REG_ADCGAIN2      0x59U

/* SYS_STAT bits */
#define BQ_SYS_STAT_OCD            (1U << 0)
#define BQ_SYS_STAT_SCD            (1U << 1)
#define BQ_SYS_STAT_OV             (1U << 2)
#define BQ_SYS_STAT_UV             (1U << 3)
#define BQ_SYS_STAT_OVRD_ALERT     (1U << 4)
#define BQ_SYS_STAT_DEVICE_XREADY  (1U << 5)
#define BQ_SYS_STAT_CC_READY       (1U << 7)

/* SYS_CTRL1 bits */
#define BQ_SYS_CTRL1_SHUT_A        (1U << 0)
#define BQ_SYS_CTRL1_SHUT_B        (1U << 1)
#define BQ_SYS_CTRL1_TEMP_SEL      (1U << 3)
#define BQ_SYS_CTRL1_ADC_EN        (1U << 4)

/* SYS_CTRL2 bits */
#define BQ_SYS_CTRL2_CHG_ON        (1U << 0)
#define BQ_SYS_CTRL2_DSG_ON        (1U << 1)
#define BQ_SYS_CTRL2_CC_ONESHOT    (1U << 5)
#define BQ_SYS_CTRL2_CC_EN         (1U << 6)
#define BQ_SYS_CTRL2_DELAY_DIS     (1U << 7)

typedef struct {
    uint32_t total_xfer;
    uint32_t crc_err_cnt;
    uint32_t nack_err_cnt;
    uint32_t timeout_cnt;
} bq76920_stats_t;

bms_error_t bq_reg_read8(uint8_t reg, uint8_t *out);
bms_error_t bq_reg_read_n(uint8_t reg, uint8_t *buf, size_t n);
bms_error_t bq_reg_write8(uint8_t reg, uint8_t val);

void bq76920_stats_get(bq76920_stats_t *out);

#ifdef __cplusplus
}
#endif

#endif /* DEVICE_BQ76920_REGS_H */
