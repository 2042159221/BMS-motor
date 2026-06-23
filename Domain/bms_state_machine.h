/**
 * @file bms_state_machine.h
 */
#ifndef BMS_STATE_MACHINE_H
#define BMS_STATE_MACHINE_H

#include "bms_model.h"

#ifdef __cplusplus
extern "C" {
#endif

bms_state_t bms_state_machine_next(bms_state_t current, const bms_snapshot_t *snap);

#ifdef __cplusplus
}
#endif

#endif /* BMS_STATE_MACHINE_H */
