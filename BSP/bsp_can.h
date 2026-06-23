/**
 * @file    bsp_can.h
 * @brief   CAN Port：阶段 1 占位，CubeMX 启用 bxCAN 后替换。
 */
#ifndef BSP_CAN_H
#define BSP_CAN_H

#include <stdint.h>
#include <stddef.h>
#include "bms_error.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t id;
    uint8_t  dlc;
    uint8_t  data[8];
    uint8_t  extended;     /* 0=标准 11bit, 1=扩展 29bit */
} bsp_can_frame_t;

bms_error_t bsp_can_init(void);
bms_error_t bsp_can_send(const bsp_can_frame_t *frame, uint32_t timeout_ms);
bms_error_t bsp_can_recv(bsp_can_frame_t *frame, uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif /* BSP_CAN_H */
