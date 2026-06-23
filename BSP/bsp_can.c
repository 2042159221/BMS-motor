/**
 * @file bsp_can.c
 * @brief 阶段 1 占位。
 */
#include "bsp_can.h"

bms_error_t bsp_can_init(void)              { return BMS_OK; }
bms_error_t bsp_can_send(const bsp_can_frame_t *frame, uint32_t timeout_ms)
{
    (void)frame; (void)timeout_ms;
    return BMS_ERR_NOT_READY;
}
bms_error_t bsp_can_recv(bsp_can_frame_t *frame, uint32_t timeout_ms)
{
    (void)frame; (void)timeout_ms;
    return BMS_ERR_NOT_READY;
}
