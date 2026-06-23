/**
 * @file    board_pins.h
 * @brief   板级网表事实（来自 docs/BMS-实板网表硬件资源整理.md）。
 *
 * 维护原则：
 *   - 本文件只能登记 CubeMX 已经在 GPIO/外设中确认的引脚；未确认的项保留 TODO。
 *   - 上层代码不直接引用 GPIOx_Pin_x，全部通过本文件的语义化别名访问。
 */
#ifndef BOARD_PINS_H
#define BOARD_PINS_H

#include "main.h"   /* CubeMX 自动声明的引脚宏（如 LED_GPIO_Port） */

/* ----------------------------------------------------------------
 * UART
 * ---------------------------------------------------------------- */
#define BOARD_DEBUG_UART        huart1   /* 由 CubeMX 在 usart.c 中声明 */

/* ----------------------------------------------------------------
 * 下列模块在 CubeMX 中尚未启用，预留位置；
 * 当 CubeMX 后续打开 I2C1/CAN/SPI1 时补齐：
 *   BOARD_BQ76920_I2C / BOARD_OLED_I2C / BOARD_EEPROM_I2C
 *   BOARD_CAN_HANDLE / BOARD_LORA_SPI
 * ---------------------------------------------------------------- */

#endif /* BOARD_PINS_H */
