/**
 * @file    bms_model.h
 * @brief   BMS 跨层数据契约：状态快照与控制请求。
 *
 * 设计约束：
 *   - 不依赖 HAL；
 *   - 数据是值语义，跨层传 const* / 拷贝；
 *   - 快照由 sample_service 持有；DisplayTask / CanTask 只读。
 */
#ifndef BMS_MODEL_H
#define BMS_MODEL_H

#include <stdint.h>
#include <stdbool.h>
#include "fixed_point.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 故障位域 */
typedef enum {
    BMS_FAULT_NONE      = 0,
    BMS_FAULT_OV        = (1U << 0),
    BMS_FAULT_UV        = (1U << 1),
    BMS_FAULT_OCD       = (1U << 2),
    BMS_FAULT_SCD       = (1U << 3),
    BMS_FAULT_OT        = (1U << 4),
    BMS_FAULT_UT        = (1U << 5),
    BMS_FAULT_AFE_COMM  = (1U << 6),
    BMS_FAULT_INTERNAL  = (1U << 7)
} bms_fault_bit_t;

typedef uint32_t bms_fault_flags_t;

/* 系统主状态 */
typedef enum {
    BMS_STATE_INIT = 0,
    BMS_STATE_IDLE,
    BMS_STATE_CHARGE,
    BMS_STATE_DISCHARGE,
    BMS_STATE_FAULT,
    BMS_STATE_SLEEP
} bms_state_t;

/* 跨层快照 */
typedef struct {
    millivolt_t       cell_mv[5];
    millivolt_t       pack_mv;
    milliamp_t        current_ma;
    decicelsius_t     temp_dc;
    soc_percent_t     soc;
    bms_fault_flags_t fault_flags;
    bms_state_t       state;
    bool              chg_enabled;
    bool              dsg_enabled;
    uint32_t          timestamp_ms;
    bool              valid;
} bms_snapshot_t;

/* 控制请求来源 */
typedef enum {
    BMS_REQ_SRC_LOCAL = 0,
    BMS_REQ_SRC_CAN,
    BMS_REQ_SRC_MODBUS
} bms_req_src_t;

typedef enum {
    BMS_CMD_NONE = 0,
    BMS_CMD_ENABLE_CHG,
    BMS_CMD_DISABLE_CHG,
    BMS_CMD_ENABLE_DSG,
    BMS_CMD_DISABLE_DSG,
    BMS_CMD_CLEAR_FAULT,
    BMS_CMD_ENTER_SLEEP
} bms_cmd_t;

typedef struct {
    bms_cmd_t      cmd;
    bms_req_src_t  source;
    uint32_t       req_id;
    uint32_t       timestamp_ms;
} bms_control_request_t;

#ifdef __cplusplus
}
#endif

#endif /* BMS_MODEL_H */
