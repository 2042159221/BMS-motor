/**
 * @file task_modbus.c
 * @brief 阶段 4 才接入；当前阻塞等待，避免占用 CPU。
 */
#include "task_modbus.h"
#include "FreeRTOS.h"
#include "task.h"

void task_modbus_entry(void *arg)
{
    (void)arg;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
