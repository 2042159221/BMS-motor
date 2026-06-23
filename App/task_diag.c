/**
 * @file task_diag.c
 * @brief 周期输出心跳与堆余量；后续接入任务水位、I2C NACK 计数等。
 */
#include "task_diag.h"
#include "bsp_log.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>

void task_diag_entry(void *arg)
{
    (void)arg;
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        char line[64];
        int n = snprintf(line, sizeof(line),
                         "[DIAG] heap_free=%u\r\n",
                         (unsigned)xPortGetFreeHeapSize());
        if (n > 0) bsp_log_write_n(line, (size_t)n);
        vTaskDelayUntil(&last, pdMS_TO_TICKS(5000));
    }
}
