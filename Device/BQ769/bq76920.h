/**
 * @file    bq76920.h
 * @brief   BQ76920 (BQ7692003PWR) AFE 驱动接口。
 *
 * 阶段 1：仅给出接口骨架，实现位 stub，等 BSP I2C 落地后补全。
 * 单位与符号约定见 Common/fixed_point.h。
 */
#ifndef DEVICE_BQ76920_H
#define DEVICE_BQ76920_H

#include <stdint.h>
#include <stdbool.h>
#include "bms_error.h"
#include "fixed_point.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    millivolt_t   cell_mv[5];
    millivolt_t   pack_mv;
    milliamp_t    current_ma;
    decicelsius_t temp_dc;
    uint8_t       sys_stat;        /* 原始 SYS_STAT */
    bool          chg_on;
    bool          dsg_on;
} bq76920_sample_t;

bms_error_t bq76920_init(void);
bms_error_t bq76920_read_sample(bq76920_sample_t *out);
bms_error_t bq76920_set_chg(bool on);
bms_error_t bq76920_set_dsg(bool on);
bms_error_t bq76920_clear_faults(uint8_t mask);

#ifdef __cplusplus
}
#endif

#endif /* DEVICE_BQ76920_H */
