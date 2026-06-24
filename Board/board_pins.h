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

#include "main.h"   /* CubeMX 自动声明的引脚宏（如 BQ769_WAKEUP_Pin） */
#include "i2c.h"    /* CubeMX 自动声明的 hi2c2 */

/* ----------------------------------------------------------------
 * UART
 * ---------------------------------------------------------------- */
#define BOARD_DEBUG_UART        huart1   /* 由 CubeMX 在 usart.c 中声明 */

/* ----------------------------------------------------------------
 * I2C2: BQ76920 / OLED / M24C02 共线于 PB10/PB11
 * ---------------------------------------------------------------- */
#define BOARD_I2C_SHARED_HANDLE     hi2c2
#define BOARD_BQ76920_I2C           BOARD_I2C_SHARED_HANDLE
#define BOARD_OLED_I2C              BOARD_I2C_SHARED_HANDLE
#define BOARD_EEPROM_I2C            BOARD_I2C_SHARED_HANDLE

#define BOARD_BQ76920_ADDR_7B       0x08U
#define BOARD_OLED_ADDR_7B          0x3CU
#define BOARD_EEPROM_ADDR_7B        0x50U

/* ----------------------------------------------------------------
 * BQ76920 wake/TS1 assist GPIO
 * ---------------------------------------------------------------- */
#define BOARD_BQ76920_WAKE_GPIO_Port    BQ769_WAKEUP_GPIO_Port
#define BOARD_BQ76920_WAKE_Pin          BQ769_WAKEUP_Pin

#endif /* BOARD_PINS_H */
