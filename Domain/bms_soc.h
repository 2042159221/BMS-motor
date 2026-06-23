/**
 * @file bms_soc.h
 */
#ifndef BMS_SOC_H
#define BMS_SOC_H

#include "bms_model.h"

#ifdef __cplusplus
extern "C" {
#endif

soc_percent_t bms_soc_from_ocv(millivolt_t cell_mv_avg, decicelsius_t temp_dc);

#ifdef __cplusplus
}
#endif

#endif /* BMS_SOC_H */
