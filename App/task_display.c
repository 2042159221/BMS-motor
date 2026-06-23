/**
 * @file task_display.c
 * @brief 周期显示任务：优先刷新 OLED，未就绪时自动回退串口。
 */
#include "task_display.h"
#include "bms_display_service.h"
#include "FreeRTOS.h"
#include "task.h"

void task_display_entry(void *arg)
{
    (void)arg;
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        (void)bms_display_service_render();
        vTaskDelayUntil(&last, pdMS_TO_TICKS(1000));
    }
}
