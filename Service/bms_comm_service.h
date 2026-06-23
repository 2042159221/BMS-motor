/**
 * @file bms_comm_service.h
 * @brief 通信入口集合（CAN / Modbus / LoRa 共用）。阶段 1 仅声明。
 */
#ifndef BMS_COMM_SERVICE_H
#define BMS_COMM_SERVICE_H

#include "bms_error.h"

#ifdef __cplusplus
extern "C" {
#endif

bms_error_t bms_comm_service_init(void);

#ifdef __cplusplus
}
#endif

#endif /* BMS_COMM_SERVICE_H */
