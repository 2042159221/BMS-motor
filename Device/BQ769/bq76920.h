/**
 * @file    bq76920.h
 * @brief   BQ76920 (BQ7692003PWR) AFE 驱动接口。
 *
 * M1：真实 I2C + PEC 驱动，单位与符号约定见 Common/fixed_point.h。
 */
#ifndef DEVICE_BQ76920_H
#define DEVICE_BQ76920_H

#include <stdint.h>
#include <stdbool.h>
#include "bms_error.h"
#include "fixed_point.h"
#include "bq76920_regs.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    millivolt_t   cell_mv[5];
    millivolt_t   pack_mv;
    milliamp_t    current_ma;
    decicelsius_t temp_dc;
    uint8_t       sys_stat;        /* 原始 SYS_STAT */
    bool          cc_ready;
    bool          chg_on;
    bool          dsg_on;
} bq76920_sample_t;

bms_error_t bq76920_init(void);
bms_error_t bq76920_read_sample(bq76920_sample_t *out);
bms_error_t bq76920_set_chg(bool on);
bms_error_t bq76920_set_dsg(bool on);
bms_error_t bq76920_clear_faults(uint8_t mask);
void        bq76920_get_stats(bq76920_stats_t *out);

#ifdef __cplusplus
}
#endif

#endif /* DEVICE_BQ76920_H */
