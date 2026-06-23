/**
 * @file    bsp_log.h
 * @brief   单一日志 Port。当前实现走 USART1 阻塞输出；后续可替换为 DMA / 队列。
 *
 * 设计意图：业务层全部通过本接口，禁止直接 printf / HAL_UART_Transmit。
 */
#ifndef BSP_LOG_H
#define BSP_LOG_H

#include <stddef.h>
#include "bms_error.h"

#ifdef __cplusplus
extern "C" {
#endif

bms_error_t bsp_log_init(void);
void        bsp_log_write(const char *str);                 /* 以 0 结尾的 C 字符串 */
void        bsp_log_write_n(const char *buf, size_t len);   /* 二进制安全 */

#ifdef __cplusplus
}
#endif

#endif /* BSP_LOG_H */
