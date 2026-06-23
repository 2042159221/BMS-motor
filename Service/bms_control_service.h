/**
 * @file bms_control_service.h
 * @brief 控制服务：接收 control_request，经 Domain 检查后写 BQ76920。
 *        队列由本服务持有；CanTask / ModbusTask 调用 submit 接口入队。
 */
#ifndef BMS_CONTROL_SERVICE_H
#define BMS_CONTROL_SERVICE_H

#include "bms_model.h"
#include "bms_error.h"

#ifdef __cplusplus
extern "C" {
#endif

bms_error_t bms_control_service_init(void);
bms_error_t bms_control_service_submit(const bms_control_request_t *req, uint32_t timeout_ms);
bms_error_t bms_control_service_step(uint32_t wait_ms);    /* 由 ControlTask / CanTask 调用 */

#ifdef __cplusplus
}
#endif

#endif /* BMS_CONTROL_SERVICE_H */
