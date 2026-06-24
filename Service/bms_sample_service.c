/**
 * @file bms_sample_service.c
 * @brief BQ76920 sampling orchestration and snapshot update.
 */
#include "bms_sample_service.h"
#include "bsp_time.h"
#include "bq76920.h"
#include "bms_protection.h"
#include "bms_state_machine.h"
#include "bms_soc.h"
#include "bms_fault.h"
#include "board_config.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include <string.h>

static bms_snapshot_t    s_snap;
static bms_fault_state_t s_fault;
static SemaphoreHandle_t s_mutex;

static bms_fault_flags_t fault_flags_from_sys_stat(uint8_t sys_stat)
{
    bms_fault_flags_t flags = BMS_FAULT_NONE;

    if ((sys_stat & BQ_SYS_STAT_OV) != 0U) {
        flags |= BMS_FAULT_OV;
    }
    if ((sys_stat & BQ_SYS_STAT_UV) != 0U) {
        flags |= BMS_FAULT_UV;
    }
    if ((sys_stat & BQ_SYS_STAT_OCD) != 0U) {
        flags |= BMS_FAULT_OCD;
    }
    if ((sys_stat & BQ_SYS_STAT_SCD) != 0U) {
        flags |= BMS_FAULT_SCD;
    }
    if ((sys_stat & (BQ_SYS_STAT_DEVICE_XREADY | BQ_SYS_STAT_OVRD_ALERT)) != 0U) {
        flags |= BMS_FAULT_INTERNAL;
    }

    return flags;
}

bms_error_t bms_sample_service_init(void)
{
    memset(&s_snap, 0, sizeof(s_snap));
    bms_fault_init(&s_fault);
    s_snap.state = BMS_STATE_INIT;
    s_snap.valid = false;
    s_mutex = xSemaphoreCreateMutex();
    return (s_mutex != NULL) ? BMS_OK : BMS_ERR_HW;
}

bms_error_t bms_sample_service_step(void)
{
    bq76920_sample_t raw;
    bms_error_t err = bq76920_read_sample(&raw);

    bms_snapshot_t local;
    memset(&local, 0, sizeof(local));
    local.timestamp_ms = bsp_time_ms();

    if (err == BMS_OK) {
        for (unsigned i = 0; i < BOARD_CELL_COUNT; ++i) {
            local.cell_mv[i] = raw.cell_mv[i];
        }
        local.pack_mv      = raw.pack_mv;
        local.current_ma   = raw.current_ma;
        local.temp_dc      = raw.temp_dc;
        local.chg_enabled  = raw.chg_on;
        local.dsg_enabled  = raw.dsg_on;
        local.fault_flags  = fault_flags_from_sys_stat(raw.sys_stat);
        local.valid        = true;

        /* 平均电压 -> SOC（阶段 2 再考虑温度补偿与库仑积分） */
        uint32_t sum = 0;
        for (unsigned i = 0; i < BOARD_CELL_COUNT; ++i) sum += local.cell_mv[i];
        local.soc = bms_soc_from_ocv((millivolt_t)(sum / BOARD_CELL_COUNT), local.temp_dc);
    } else {
        local.valid = false;
        local.fault_flags = BMS_FAULT_AFE_COMM;
    }

    bms_fault_flags_t cur = local.fault_flags;
    if (local.valid) {
        cur |= bms_protection_evaluate(&local);
    } else {
        cur |= BMS_FAULT_AFE_COMM;
    }
    bms_fault_update(&s_fault, cur, local.timestamp_ms);
    local.fault_flags = s_fault.latched;

    bms_state_t next = bms_state_machine_next(s_snap.state, &local);
    local.state = next;

    if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
        s_snap = local;
        xSemaphoreGive(s_mutex);
        return BMS_OK;
    }
    return BMS_ERR_BUSY;
}

void bms_sample_service_get_snapshot(bms_snapshot_t *out)
{
    if (!out) return;
    if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
        *out = s_snap;
        xSemaphoreGive(s_mutex);
    } else {
        memset(out, 0, sizeof(*out));
        out->valid = false;
    }
}
