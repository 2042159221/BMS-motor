/**
 * @file bms_fault.c
 */
#include "bms_fault.h"

void bms_fault_init(bms_fault_state_t *st)
{
    if (!st) return;
    st->latched = BMS_FAULT_NONE;
    st->last_set_ms = 0;
}

void bms_fault_update(bms_fault_state_t *st, bms_fault_flags_t cur, uint32_t now_ms)
{
    if (!st) return;
    if (cur != BMS_FAULT_NONE) {
        st->latched |= cur;
        st->last_set_ms = now_ms;
    }
}

void bms_fault_clear(bms_fault_state_t *st, bms_fault_flags_t mask)
{
    if (!st) return;
    st->latched &= ~mask;
}
