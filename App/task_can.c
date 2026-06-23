/**
 * @file task_can.c
 * @brief 阶段 1：CubeMX 未启用 CAN，此任务挂起等待。
 */
#include "task_can.h"
#include "FreeRTOS.h"
#include "task.h"

void task_can_entry(void *arg)
{
    (void)arg;
    for (;;) {
        /* TODO: bsp_can_recv -> 校验 -> bms_control_service_submit -> 回执 */
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
