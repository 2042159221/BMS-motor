/**
 * @file bsp_time.c
 */
#include "bsp_time.h"
#include "stm32f1xx_hal.h"
#include "FreeRTOS.h"
#include "task.h"

uint32_t bsp_time_ms(void)
{
    return HAL_GetTick();
}

void bsp_time_delay_ms(uint32_t ms)
{
    if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
        vTaskDelay(pdMS_TO_TICKS(ms));
    } else {
        HAL_Delay(ms);
    }
}
