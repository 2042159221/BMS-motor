/**
 * @file app_hooks.c
 * @brief FreeRTOS 应用钩子集中点：configASSERT / 栈溢出 / malloc 失败。
 *
 * 与生成层解耦：CubeMX regenerate 不会触及本文件。
 */
#include "FreeRTOS.h"
#include "task.h"
#include "bsp_log.h"
#include <stdio.h>

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    char line[64];
    int n = snprintf(line, sizeof(line), "[FRTOS] STACK OVF: %s\r\n", pcTaskName);
    if (n > 0) bsp_log_write_n(line, (size_t)n);
    taskDISABLE_INTERRUPTS();
    for (;;) { }
}

void vApplicationMallocFailedHook(void)
{
    bsp_log_write("[FRTOS] MALLOC FAILED\r\n");
    taskDISABLE_INTERRUPTS();
    for (;;) { }
}

void vAssertCalled(const char *pcFile, unsigned long ulLine)
{
    char line[96];
    int n = snprintf(line, sizeof(line), "[FRTOS] ASSERT %s:%lu\r\n", pcFile, ulLine);
    if (n > 0) bsp_log_write_n(line, (size_t)n);
    taskDISABLE_INTERRUPTS();
    for (;;) { }
}
