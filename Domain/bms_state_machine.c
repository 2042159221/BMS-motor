/**
 * @file bms_state_machine.c
 * @brief 纯函数风格状态迁移；不持有外部状态，便于 PC 单测。
 */
#include "bms_state_machine.h"

bms_state_t bms_state_machine_next(bms_state_t current, const bms_snapshot_t *snap)
{
    if (!snap || !snap->valid) {
        return BMS_STATE_FAULT;
    }
    if (snap->fault_flags != BMS_FAULT_NONE) {
        return BMS_STATE_FAULT;
    }

    switch (current) {
    case BMS_STATE_INIT:
        return BMS_STATE_IDLE;
    case BMS_STATE_IDLE:
        if (snap->current_ma > 50)        return BMS_STATE_CHARGE;
        if (snap->current_ma < -50)       return BMS_STATE_DISCHARGE;
        return BMS_STATE_IDLE;
    case BMS_STATE_CHARGE:
        if (snap->current_ma <= 0)        return BMS_STATE_IDLE;
        return BMS_STATE_CHARGE;
    case BMS_STATE_DISCHARGE:
        if (snap->current_ma >= 0)        return BMS_STATE_IDLE;
        return BMS_STATE_DISCHARGE;
    case BMS_STATE_FAULT:
        /* 故障恢复由 ClearFault 控制请求负责，状态机本身不自动复位 */
        return BMS_STATE_FAULT;
    case BMS_STATE_SLEEP:
    default:
        return current;
    }
}
