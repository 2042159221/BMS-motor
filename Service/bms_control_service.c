/**
 * @file bms_control_service.c
 * @brief 控制链路：所有写 BQ769 CHG/DSG 的入口；故障状态下拒绝远程命令。
 */
#include "bms_control_service.h"
#include "bms_sample_service.h"
#include "bq76920.h"
#include "bsp_log.h"
#include "FreeRTOS.h"
#include "queue.h"

#define CONTROL_QUEUE_LEN 8

static QueueHandle_t s_q;

bms_error_t bms_control_service_init(void)
{
    s_q = xQueueCreate(CONTROL_QUEUE_LEN, sizeof(bms_control_request_t));
    return (s_q != NULL) ? BMS_OK : BMS_ERR_HW;
}

bms_error_t bms_control_service_submit(const bms_control_request_t *req, uint32_t timeout_ms)
{
    if (!req || !s_q) return BMS_ERR_PARAM;
    return (xQueueSend(s_q, req, pdMS_TO_TICKS(timeout_ms)) == pdTRUE) ? BMS_OK : BMS_ERR_TIMEOUT;
}

static bms_error_t apply_locked(const bms_control_request_t *req)
{
    bms_snapshot_t snap;
    bms_sample_service_get_snapshot(&snap);

    /* Domain 检查：故障状态下拒绝任何启用类命令 */
    if (snap.fault_flags != BMS_FAULT_NONE) {
        if (req->cmd == BMS_CMD_ENABLE_CHG || req->cmd == BMS_CMD_ENABLE_DSG) {
            bsp_log_write("[CTRL] reject: fault latched\r\n");
            return BMS_ERR_PROTECTED;
        }
    }

    switch (req->cmd) {
    case BMS_CMD_ENABLE_CHG:   return bq76920_set_chg(true);
    case BMS_CMD_DISABLE_CHG:  return bq76920_set_chg(false);
    case BMS_CMD_ENABLE_DSG:   return bq76920_set_dsg(true);
    case BMS_CMD_DISABLE_DSG:  return bq76920_set_dsg(false);
    case BMS_CMD_CLEAR_FAULT:  return bq76920_clear_faults(0xFFU);
    case BMS_CMD_ENTER_SLEEP:  return BMS_ERR_UNSUPPORTED;   /* 阶段 1 未实现 */
    case BMS_CMD_NONE:
    default:                   return BMS_ERR_PARAM;
    }
}

bms_error_t bms_control_service_step(uint32_t wait_ms)
{
    bms_control_request_t req;
    if (!s_q) return BMS_ERR_NOT_READY;
    if (xQueueReceive(s_q, &req, pdMS_TO_TICKS(wait_ms)) != pdTRUE) {
        return BMS_ERR_TIMEOUT;
    }
    return apply_locked(&req);
}
