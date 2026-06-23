/**
 * @file bms_sample_service.h
 * @brief 采样服务：唯一拥有 BMS 快照的模块。
 */
#ifndef BMS_SAMPLE_SERVICE_H
#define BMS_SAMPLE_SERVICE_H

#include "bms_model.h"
#include "bms_error.h"

#ifdef __cplusplus
extern "C" {
#endif

bms_error_t bms_sample_service_init(void);
bms_error_t bms_sample_service_step(void);   /* 由 BatteryTask 周期调用 */
void        bms_sample_service_get_snapshot(bms_snapshot_t *out);

#ifdef __cplusplus
}
#endif

#endif /* BMS_SAMPLE_SERVICE_H */
