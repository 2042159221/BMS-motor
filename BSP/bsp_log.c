/**
 * @file bsp_log.c
 * @brief 阶段 1 实现：USART1 阻塞输出 + FreeRTOS mutex 串行化。
 */
#include "bsp_log.h"
#include "board_pins.h"
#include "usart.h"
#include "stm32f1xx_hal.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include <string.h>

static SemaphoreHandle_t s_log_mutex = NULL;

bms_error_t bsp_log_init(void)
{
    if (s_log_mutex != NULL) {
        return BMS_OK;
    }
    s_log_mutex = xSemaphoreCreateMutex();
    return (s_log_mutex != NULL) ? BMS_OK : BMS_ERR_HW;
}

void bsp_log_write_n(const char *buf, size_t len)
{
    if (!buf || len == 0) {
        return;
    }

    /* 调度器未启动时直接发，避免 mutex 死锁 */
    if (s_log_mutex == NULL) {
        (void)HAL_UART_Transmit(&BOARD_DEBUG_UART, (uint8_t *)buf, (uint16_t)len, 100);
        return;
    }

    if (xSemaphoreTake(s_log_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        (void)HAL_UART_Transmit(&BOARD_DEBUG_UART, (uint8_t *)buf, (uint16_t)len, 100);
        xSemaphoreGive(s_log_mutex);
    }
}

void bsp_log_write(const char *str)
{
    if (str) {
        bsp_log_write_n(str, strlen(str));
    }
}
