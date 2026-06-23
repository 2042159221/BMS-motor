/**
 * @file    bsp_gpio.h
 * @brief   语义化的板级 GPIO Port。当前只暴露 LED 写入接口（如有）。
 */
#ifndef BSP_GPIO_H
#define BSP_GPIO_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

void bsp_gpio_init(void);
void bsp_gpio_led_set(bool on);    /* 板上若无 LED，则为 NOP */

#ifdef __cplusplus
}
#endif

#endif /* BSP_GPIO_H */
