/**
 * @file bms_protection.c
 * @brief OV/UV/OT/UT 的纯函数判定。OCD/SCD 由 BQ76920 硬件比较器给出，
 *        软件层只读取 SYS_STAT 后映射；本文件先实现可纯函数测试的部分。
 */
#include "bms_protection.h"
#include "board_config.h"

bms_fault_flags_t bms_protection_evaluate(const bms_snapshot_t *snap)
{
    bms_fault_flags_t flags = BMS_FAULT_NONE;
    if (!snap || !snap->valid) {
        return BMS_FAULT_AFE_COMM;
    }

    for (unsigned i = 0; i < BOARD_CELL_COUNT; ++i) {
        if (snap->cell_mv[i] >= BOARD_CELL_OV_MV_DEFAULT) flags |= BMS_FAULT_OV;
        if (snap->cell_mv[i] <= BOARD_CELL_UV_MV_DEFAULT) flags |= BMS_FAULT_UV;
    }
    if (snap->temp_dc >= BOARD_OT_DECI_C_DEFAULT) flags |= BMS_FAULT_OT;
    if (snap->temp_dc <= BOARD_UT_DECI_C_DEFAULT) flags |= BMS_FAULT_UT;

    return flags;
}
