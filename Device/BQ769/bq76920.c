/**
 * @file bq76920.c
 * @brief BQ76920 AFE business driver: init, conversion, sampling and FET control.
 */
#include "bq76920.h"
#include "board_config.h"
#include "board_pins.h"
#include "bsp_i2c.h"
#include "bsp_log.h"
#include "bsp_time.h"
#include "stm32f1xx_hal.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define BQ_CC_CFG_VALUE              0x19U
#define BQ_WAKE_PULSE_MS             5U
#define BQ_WAKE_SETTLE_MS            1000U
#define BQ_ADC_MAX_MV                5000
#define BQ_PACK_MAX_MV               65535
#define BQ_TS_ADC_UV_PER_LSB         382
#define BQ_CC_LSB_NV                 8440

static uint16_t s_gain_uv_per_lsb = 365U;
static int8_t s_offset_mv = 0;
static bool s_inited = false;

typedef struct {
    uint32_t resistance_ohm;
    decicelsius_t temp_dc;
} ntc_point_t;

/* MF52A103F3950, R25=10k, B25/50=3950K, 5°C spacing. */
static const ntc_point_t s_ntc_table[] = {
    { 1288234U, -550 },
    { 858613U, -500 },
    { 582536U, -450 },
    { 401860U, -400 },
    { 281577U, -350 },
    { 200204U, -300 },
    { 144317U, -250 },
    { 105385U, -200 },
    { 77898U, -150 },
    { 58246U, -100 },
    { 44026U, -50 },
    { 33621U, 0 },
    { 25925U, 50 },
    { 20175U, 100 },
    { 15837U, 150 },
    { 12535U, 200 },
    { 10000U, 250 },
    { 8037U, 300 },
    { 6506U, 350 },
    { 5301U, 400 },
    { 4348U, 450 },
    { 3588U, 500 },
    { 2978U, 550 },
    { 2486U, 600 },
    { 2086U, 650 },
    { 1760U, 700 },
    { 1492U, 750 },
    { 1270U, 800 },
    { 1087U, 850 },
    { 934U, 900 },
    { 805U, 950 },
    { 698U, 1000 },
    { 606U, 1050 },
    { 529U, 1100 },
    { 463U, 1150 },
    { 407U, 1200 },
    { 359U, 1250 },
};

static void bq_logf(const char *fmt, ...)
{
    char line[128];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);

    if (n <= 0) {
        return;
    }

    size_t len = (n < (int)sizeof(line)) ? (size_t)n : (sizeof(line) - 1U);
    bsp_log_write_n(line, len);
}

static int32_t clamp_i32(int32_t v, int32_t lo, int32_t hi)
{
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

static uint16_t raw14_from_pair(const uint8_t pair[2])
{
    return (uint16_t)((((uint16_t)pair[0] & 0x3FU) << 8) | pair[1]);
}

static void bq_wake_normal(void)
{
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin = BOARD_BQ76920_WAKE_Pin;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;

    HAL_GPIO_WritePin(BOARD_BQ76920_WAKE_GPIO_Port, BOARD_BQ76920_WAKE_Pin, GPIO_PIN_SET);
    HAL_GPIO_Init(BOARD_BQ76920_WAKE_GPIO_Port, &gpio);
    HAL_GPIO_WritePin(BOARD_BQ76920_WAKE_GPIO_Port, BOARD_BQ76920_WAKE_Pin, GPIO_PIN_SET);
    bsp_time_delay_ms(BQ_WAKE_PULSE_MS);
    HAL_GPIO_WritePin(BOARD_BQ76920_WAKE_GPIO_Port, BOARD_BQ76920_WAKE_Pin, GPIO_PIN_RESET);
    bsp_time_delay_ms(BQ_WAKE_SETTLE_MS);
}

static bms_error_t load_calibration(void)
{
    uint8_t g1 = 0U;
    uint8_t g2 = 0U;
    uint8_t off = 0U;
    bms_error_t err;

    err = bq_reg_read8(BQ_REG_ADCGAIN1, &g1);
    if (err != BMS_OK) {
        return err;
    }
    err = bq_reg_read8(BQ_REG_ADCGAIN2, &g2);
    if (err != BMS_OK) {
        return err;
    }
    err = bq_reg_read8(BQ_REG_ADCOFFSET, &off);
    if (err != BMS_OK) {
        return err;
    }

    uint8_t gain_bits = (uint8_t)(((g1 & 0x0CU) << 1) | ((g2 & 0xE0U) >> 5));
    s_gain_uv_per_lsb = (uint16_t)(365U + gain_bits);
    s_offset_mv = (int8_t)off;
    return BMS_OK;
}

static millivolt_t cell_to_mv(uint16_t adc)
{
    int32_t mv = ((int32_t)adc * (int32_t)s_gain_uv_per_lsb) / 1000 + (int32_t)s_offset_mv;
    return (millivolt_t)clamp_i32(mv, 0, BQ_ADC_MAX_MV);
}

static millivolt_t pack_to_mv(uint16_t adc)
{
    int32_t mv = ((4 * (int32_t)adc * (int32_t)s_gain_uv_per_lsb) / 1000)
               + ((int32_t)BOARD_CELL_COUNT * (int32_t)s_offset_mv);
    return (millivolt_t)clamp_i32(mv, 0, BQ_PACK_MAX_MV);
}

static milliamp_t cc_to_ma(int16_t cc)
{
    int32_t numerator = (int32_t)cc * BQ_CC_LSB_NV;
    int32_t denom = (int32_t)BOARD_SHUNT_RESISTOR_MICRO_OHM;

    if (numerator >= 0) {
        numerator += denom / 2;
    } else {
        numerator -= denom / 2;
    }

    return (milliamp_t)(numerator / denom);
}

static bms_error_t ts_to_temp_dc(uint16_t ts_adc, decicelsius_t *out)
{
    if (out == NULL) {
        return BMS_ERR_PARAM;
    }

    int32_t v_mv = ((int32_t)ts_adc * BQ_TS_ADC_UV_PER_LSB) / 1000;
    if (v_mv <= 0 || v_mv >= (int32_t)BOARD_NTC_REF_MV) {
        return BMS_ERR_HW;
    }

    uint32_t r_ntc = (uint32_t)(((uint64_t)BOARD_NTC_R25_OHM * (uint32_t)v_mv)
                     / ((uint32_t)BOARD_NTC_REF_MV - (uint32_t)v_mv));
    const size_t count = sizeof(s_ntc_table) / sizeof(s_ntc_table[0]);

    if (r_ntc >= s_ntc_table[0].resistance_ohm) {
        *out = s_ntc_table[0].temp_dc;
        return BMS_OK;
    }
    if (r_ntc <= s_ntc_table[count - 1U].resistance_ohm) {
        *out = s_ntc_table[count - 1U].temp_dc;
        return BMS_OK;
    }

    for (size_t i = 0U; i + 1U < count; ++i) {
        const ntc_point_t cold = s_ntc_table[i];
        const ntc_point_t hot = s_ntc_table[i + 1U];
        if (r_ntc <= cold.resistance_ohm && r_ntc >= hot.resistance_ohm) {
            uint32_t span_r = cold.resistance_ohm - hot.resistance_ohm;
            uint32_t delta_r = cold.resistance_ohm - r_ntc;
            int32_t span_t = (int32_t)hot.temp_dc - (int32_t)cold.temp_dc;
            int32_t interp = (int32_t)cold.temp_dc
                           + (int32_t)((((int64_t)delta_r * span_t) + (span_r / 2U)) / span_r);
            *out = (decicelsius_t)interp;
            return BMS_OK;
        }
    }

    return BMS_ERR_HW;
}

bms_error_t bq76920_init(void)
{
    s_inited = false;
    bq_logf("[BQ769] wake pulse high %ums, settle %ums\r\n",
            (unsigned)BQ_WAKE_PULSE_MS,
            (unsigned)BQ_WAKE_SETTLE_MS);
    bq_wake_normal();

    bms_error_t err = bsp_i2c_probe(BOARD_BQ76920_ADDR_7B, 2U, 20U);
    if (err != BMS_OK) {
        bq_logf("[BQ769] i2c addr 0x%02X no ack: %d\r\n",
                (unsigned)BOARD_BQ76920_ADDR_7B,
                (int)err);
        return err;
    }
    bq_logf("[BQ769] i2c addr 0x%02X ack\r\n", (unsigned)BOARD_BQ76920_ADDR_7B);

    uint8_t sys_stat = 0U;
    err = bq_reg_read8(BQ_REG_SYS_STAT, &sys_stat);
    if (err != BMS_OK) {
        bq_logf("[BQ769] first SYS_STAT read failed: %d\r\n", (int)err);
        return err;
    }
    bq_logf("[BQ769] first SYS_STAT=0x%02X\r\n", (unsigned)sys_stat);

    err = bq_reg_write8(BQ_REG_CC_CFG, BQ_CC_CFG_VALUE);
    if (err != BMS_OK) {
        bq_logf("[BQ769] write CC_CFG failed: %d\r\n", (int)err);
        return err;
    }

    uint8_t cc_cfg = 0U;
    err = bq_reg_read8(BQ_REG_CC_CFG, &cc_cfg);
    if (err != BMS_OK) {
        bq_logf("[BQ769] readback CC_CFG failed: %d\r\n", (int)err);
        return err;
    }
    if (cc_cfg != BQ_CC_CFG_VALUE) {
        bq_logf("[BQ769] CC_CFG mismatch: 0x%02X\r\n", (unsigned)cc_cfg);
        return BMS_ERR_HW;
    }

    err = bq_reg_write8(BQ_REG_SYS_CTRL1, BQ_SYS_CTRL1_ADC_EN | BQ_SYS_CTRL1_TEMP_SEL);
    if (err != BMS_OK) {
        bq_logf("[BQ769] write SYS_CTRL1 failed: %d\r\n", (int)err);
        return err;
    }

    err = bq_reg_write8(BQ_REG_SYS_CTRL2, BQ_SYS_CTRL2_CC_EN);
    if (err != BMS_OK) {
        bq_logf("[BQ769] write SYS_CTRL2 failed: %d\r\n", (int)err);
        return err;
    }

    err = load_calibration();
    if (err != BMS_OK) {
        bq_logf("[BQ769] calibration read failed: %d\r\n", (int)err);
        return err;
    }

    (void)bq_reg_write8(BQ_REG_SYS_STAT, 0xFFU);

    s_inited = true;
    bq_logf("[BQ769] init ok, gain=%u uV/LSB, offset=%d mV\r\n",
            (unsigned)s_gain_uv_per_lsb,
            (int)s_offset_mv);
    return BMS_OK;
}

bms_error_t bq76920_read_sample(bq76920_sample_t *out)
{
    if (out == NULL) {
        return BMS_ERR_PARAM;
    }
    if (!s_inited) {
        memset(out, 0, sizeof(*out));
        return BMS_ERR_NOT_READY;
    }

    memset(out, 0, sizeof(*out));

    uint8_t cells[10];
    bms_error_t err = bq_reg_read_n(BQ_REG_VC1_HI, cells, sizeof(cells));
    if (err != BMS_OK) {
        return err;
    }

    for (unsigned i = 0U; i < BOARD_CELL_COUNT; ++i) {
        out->cell_mv[i] = cell_to_mv(raw14_from_pair(&cells[i * 2U]));
    }

    uint8_t bat[2];
    err = bq_reg_read_n(BQ_REG_BAT_HI, bat, sizeof(bat));
    if (err != BMS_OK) {
        return err;
    }
    out->pack_mv = pack_to_mv(raw14_from_pair(bat));

    uint8_t ts[2];
    err = bq_reg_read_n(BQ_REG_TS1_HI, ts, sizeof(ts));
    if (err != BMS_OK) {
        return err;
    }
    err = ts_to_temp_dc(raw14_from_pair(ts), &out->temp_dc);
    if (err != BMS_OK) {
        return err;
    }

    uint8_t sys_stat = 0U;
    err = bq_reg_read8(BQ_REG_SYS_STAT, &sys_stat);
    if (err != BMS_OK) {
        return err;
    }
    out->sys_stat = sys_stat;
    out->cc_ready = (sys_stat & BQ_SYS_STAT_CC_READY) != 0U;

    uint8_t cc[2];
    err = bq_reg_read_n(BQ_REG_CC_HI, cc, sizeof(cc));
    if (err != BMS_OK) {
        return err;
    }
    int16_t cc_raw = (int16_t)(((uint16_t)cc[0] << 8) | cc[1]);
    out->current_ma = cc_to_ma(cc_raw);

    if (out->cc_ready) {
        (void)bq_reg_write8(BQ_REG_SYS_STAT, BQ_SYS_STAT_CC_READY);
    }

    uint8_t ctrl2 = 0U;
    err = bq_reg_read8(BQ_REG_SYS_CTRL2, &ctrl2);
    if (err != BMS_OK) {
        return err;
    }
    out->chg_on = (ctrl2 & BQ_SYS_CTRL2_CHG_ON) != 0U;
    out->dsg_on = (ctrl2 & BQ_SYS_CTRL2_DSG_ON) != 0U;
    return BMS_OK;
}

static bms_error_t update_ctrl2_bit(uint8_t bit, bool on)
{
    if (!s_inited) {
        return BMS_ERR_NOT_READY;
    }

    uint8_t ctrl2 = 0U;
    bms_error_t err = bq_reg_read8(BQ_REG_SYS_CTRL2, &ctrl2);
    if (err != BMS_OK) {
        return err;
    }

    if (on) {
        ctrl2 |= bit;
    } else {
        ctrl2 &= (uint8_t)~bit;
    }

    return bq_reg_write8(BQ_REG_SYS_CTRL2, ctrl2);
}

bms_error_t bq76920_set_chg(bool on)
{
    return update_ctrl2_bit(BQ_SYS_CTRL2_CHG_ON, on);
}

bms_error_t bq76920_set_dsg(bool on)
{
    return update_ctrl2_bit(BQ_SYS_CTRL2_DSG_ON, on);
}

bms_error_t bq76920_clear_faults(uint8_t mask)
{
    if (!s_inited) {
        return BMS_ERR_NOT_READY;
    }
    return bq_reg_write8(BQ_REG_SYS_STAT, mask);
}

void bq76920_get_stats(bq76920_stats_t *out)
{
    bq76920_stats_get(out);
}
