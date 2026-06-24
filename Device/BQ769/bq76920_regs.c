/**
 * @file bq76920_regs.c
 * @brief PEC-protected BQ76920 register access.
 */
#include "bq76920_regs.h"
#include "board_pins.h"
#include "bsp_i2c.h"
#include "crc8.h"
#include <stdbool.h>
#include <string.h>

#define BQ_I2C_TIMEOUT_MS    20U
#define BQ_DEV_ADDR_7B       BOARD_BQ76920_ADDR_7B
#define BQ_ADDR_W            ((uint8_t)(BQ_DEV_ADDR_7B << 1))
#define BQ_ADDR_R            ((uint8_t)((BQ_DEV_ADDR_7B << 1) | 1U))
#define BQ_MAX_READ_BYTES    32U

static bq76920_stats_t s_stats;

static void bq_record_error(bms_error_t err)
{
    if (err == BMS_ERR_TIMEOUT) {
        s_stats.timeout_cnt++;
    } else if (err == BMS_ERR_NACK || err == BMS_ERR_HW) {
        s_stats.nack_err_cnt++;
    }
}

static uint8_t bq_read_pec(uint8_t data, bool first_byte)
{
    if (first_byte) {
        uint8_t bytes[2] = { BQ_ADDR_R, data };
        return crc8_calc(bytes, sizeof(bytes));
    }

    return crc8_calc(&data, 1U);
}

void bq76920_stats_get(bq76920_stats_t *out)
{
    if (out != NULL) {
        *out = s_stats;
    }
}

bms_error_t bq_reg_write8(uint8_t reg, uint8_t val)
{
    uint8_t pec_bytes[3] = { BQ_ADDR_W, reg, val };
    uint8_t payload[2] = { val, crc8_calc(pec_bytes, sizeof(pec_bytes)) };

    s_stats.total_xfer++;
    bms_error_t err = bsp_i2c_write(BQ_DEV_ADDR_7B,
                                    &reg,
                                    1U,
                                    payload,
                                    sizeof(payload),
                                    BQ_I2C_TIMEOUT_MS);
    if (err != BMS_OK) {
        bq_record_error(err);
    }
    return err;
}

bms_error_t bq_reg_read8(uint8_t reg, uint8_t *out)
{
    if (out == NULL) {
        return BMS_ERR_PARAM;
    }

    uint8_t rx[2] = { 0 };

    s_stats.total_xfer++;
    bms_error_t err = bsp_i2c_read(BQ_DEV_ADDR_7B,
                                   &reg,
                                   1U,
                                   rx,
                                   sizeof(rx),
                                   BQ_I2C_TIMEOUT_MS);
    if (err != BMS_OK) {
        bq_record_error(err);
        return err;
    }

    if (bq_read_pec(rx[0], true) != rx[1]) {
        s_stats.crc_err_cnt++;
        return BMS_ERR_CRC;
    }

    *out = rx[0];
    return BMS_OK;
}

bms_error_t bq_reg_read_n(uint8_t reg, uint8_t *buf, size_t n)
{
    if (buf == NULL || n == 0U || n > BQ_MAX_READ_BYTES) {
        return BMS_ERR_PARAM;
    }

    uint8_t rx[BQ_MAX_READ_BYTES * 2U];
    memset(rx, 0, sizeof(rx));

    s_stats.total_xfer++;
    bms_error_t err = bsp_i2c_read(BQ_DEV_ADDR_7B,
                                   &reg,
                                   1U,
                                   rx,
                                   n * 2U,
                                   BQ_I2C_TIMEOUT_MS);
    if (err != BMS_OK) {
        bq_record_error(err);
        return err;
    }

    for (size_t i = 0; i < n; ++i) {
        uint8_t data = rx[i * 2U];
        uint8_t pec = rx[i * 2U + 1U];
        if (bq_read_pec(data, i == 0U) != pec) {
            s_stats.crc_err_cnt++;
            return BMS_ERR_CRC;
        }
        buf[i] = data;
    }

    return BMS_OK;
}
