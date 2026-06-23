/**
 * @file bsp_gpio.c
 * @brief CubeMX 已在 gpio.c 中初始化 GPIO；本层只做语义化封装。
 */
#include "bsp_gpio.h"

void bsp_gpio_init(void)
{
    /* MX_GPIO_Init() 已在 main 中调用；此处保留，便于后续追加业务相关 GPIO。 */
}

void bsp_gpio_led_set(bool on)
{
    (void)on;
    /* 板上 LED 引脚待 CubeMX 中定义后接入 HAL_GPIO_WritePin。 */
}
