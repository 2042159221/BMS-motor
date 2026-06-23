/**
 * @file bms_fault.h
 * @brief 故障锁存与恢复条件。
 */
#ifndef BMS_FAULT_H
#define BMS_FAULT_H

#include "bms_model.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    bms_fault_flags_t latched;       /* 已锁存的故障 */
    uint32_t          last_set_ms;
} bms_fault_state_t;

void bms_fault_init(bms_fault_state_t *st);
void bms_fault_update(bms_fault_state_t *st, bms_fault_flags_t cur, uint32_t now_ms);
void bms_fault_clear (bms_fault_state_t *st, bms_fault_flags_t mask);

#ifdef __cplusplus
}
#endif

#endif /* BMS_FAULT_H */
