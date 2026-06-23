/**
 * @file bq76920.c
 * @brief 阶段 1 stub。所有方法返回 BMS_ERR_NOT_READY；接口稳定，便于上层先编译通过。
 */
#include "bq76920.h"

bms_error_t bq76920_init(void)                              { return BMS_ERR_NOT_READY; }
bms_error_t bq76920_read_sample(bq76920_sample_t *out)
{
    (void)out;
    return BMS_ERR_NOT_READY;
}
bms_error_t bq76920_set_chg(bool on)        { (void)on; return BMS_ERR_NOT_READY; }
bms_error_t bq76920_set_dsg(bool on)        { (void)on; return BMS_ERR_NOT_READY; }
bms_error_t bq76920_clear_faults(uint8_t m) { (void)m;  return BMS_ERR_NOT_READY; }
