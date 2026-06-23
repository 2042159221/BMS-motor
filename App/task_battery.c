/**
 * @file task_battery.c
 * @brief 周期 200ms 采样 + 状态推进。
 */
#include "task_battery.h"
#include "bms_sample_service.h"
#include "bms_control_service.h"

#define BATTERY_PERIOD_MS 200U

void task_battery_entry(void *arg)
{
    (void)arg;
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        (void)bms_sample_service_step();
        /* 顺带消费控制队列（短超时，避免阻塞采样节拍） */
        (void)bms_control_service_step(2);
        vTaskDelayUntil(&last, pdMS_TO_TICKS(BATTERY_PERIOD_MS));
    }
}
