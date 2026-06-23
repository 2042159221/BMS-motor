/**
 * @file    bsp_time.h
 * @brief   时间 / 延时 Port。屏蔽 HAL_GetTick / FreeRTOS osDelay 差异。
 */
#ifndef BSP_TIME_H
#define BSP_TIME_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uint32_t bsp_time_ms(void);          /* 1ms 精度的单调时间 */
void     bsp_time_delay_ms(uint32_t ms);  /* 调度器启动后走 vTaskDelay，未启动走 HAL_Delay */

#ifdef __cplusplus
}
#endif

#endif /* BSP_TIME_H */
