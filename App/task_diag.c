/**
 * @file task_diag.c
 * @brief 周期输出心跳与堆余量；后续接入任务水位、I2C NACK 计数等。
 */
#include "task_diag.h"
#include "bsp_log.h"
#include "bq76920.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>

void task_diag_entry(void *arg)
{
    (void)arg;
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        bq76920_stats_t bq_stats;
        bq76920_get_stats(&bq_stats);

        char line[128];
        int n = snprintf(line, sizeof(line),
                         "[DIAG] heap_free=%u bq_xfer=%lu crc=%lu nack=%lu to=%lu\r\n",
                         (unsigned)xPortGetFreeHeapSize(),
                         (unsigned long)bq_stats.total_xfer,
                         (unsigned long)bq_stats.crc_err_cnt,
                         (unsigned long)bq_stats.nack_err_cnt,
                         (unsigned long)bq_stats.timeout_cnt);
        if (n > 0) bsp_log_write_n(line, (size_t)n);
        vTaskDelayUntil(&last, pdMS_TO_TICKS(5000));
    }
}
