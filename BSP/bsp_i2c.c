/**
 * @file bsp_i2c.c
 * @brief 共享 I2C2 总线 BSP：BQ76920 / OLED / EEPROM 统一入口。
 */
#include "bsp_i2c.h"
#include "board_pins.h"
#include "stm32f1xx_hal.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"
#include <string.h>

#define BSP_I2C_TX_BUF_SIZE 64U

static SemaphoreHandle_t s_i2c_mutex = NULL;

static bms_error_t bsp_i2c_take(uint32_t timeout_ms)
{
    if (s_i2c_mutex == NULL) {
        return BMS_ERR_NOT_READY;
    }

    TickType_t ticks = 0;
    if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING) {
        ticks = pdMS_TO_TICKS(timeout_ms);
    }

    return (xSemaphoreTake(s_i2c_mutex, ticks) == pdTRUE) ? BMS_OK : BMS_ERR_TIMEOUT;
}

static bms_error_t bsp_i2c_map_hal(HAL_StatusTypeDef status)
{
    switch (status) {
    case HAL_OK:
        return BMS_OK;
    case HAL_TIMEOUT:
        return BMS_ERR_TIMEOUT;
    case HAL_BUSY:
        return BMS_ERR_BUSY;
    case HAL_ERROR:
    default:
        if ((HAL_I2C_GetError(&BOARD_I2C_SHARED_HANDLE) & HAL_I2C_ERROR_AF) != 0U) {
            return BMS_ERR_NACK;
        }
        return BMS_ERR_HW;
    }
}

bms_error_t bsp_i2c_init(void)
{
    if (s_i2c_mutex != NULL) {
        return BMS_OK;
    }

    s_i2c_mutex = xSemaphoreCreateMutex();
    return (s_i2c_mutex != NULL) ? BMS_OK : BMS_ERR_HW;
}

bms_error_t bsp_i2c_probe(uint8_t dev_addr, uint32_t trials, uint32_t timeout_ms)
{
    if (dev_addr > 0x7FU || trials == 0U) {
        return BMS_ERR_PARAM;
    }

    bms_error_t err = bsp_i2c_take(timeout_ms);
    if (err != BMS_OK) {
        return err;
    }

    HAL_StatusTypeDef status = HAL_I2C_IsDeviceReady(&BOARD_I2C_SHARED_HANDLE,
                                                     (uint16_t)(dev_addr << 1),
                                                     trials,
                                                     timeout_ms);
    xSemaphoreGive(s_i2c_mutex);
    return bsp_i2c_map_hal(status);
}

bms_error_t bsp_i2c_write(uint8_t dev_addr,
                          const uint8_t *reg, size_t reg_len,
                          const uint8_t *data, size_t data_len,
                          uint32_t timeout_ms)
{
    if (dev_addr > 0x7FU) {
        return BMS_ERR_PARAM;
    }
    if ((reg_len > 0U && reg == NULL) || (data_len > 0U && data == NULL)) {
        return BMS_ERR_PARAM;
    }

    size_t tx_len = reg_len + data_len;
    if (tx_len == 0U) {
        return BMS_ERR_PARAM;
    }
    if (tx_len > BSP_I2C_TX_BUF_SIZE) {
        return BMS_ERR_OVERFLOW;
    }

    uint8_t tx[BSP_I2C_TX_BUF_SIZE];
    if (reg_len > 0U) {
        memcpy(tx, reg, reg_len);
    }
    if (data_len > 0U) {
        memcpy(&tx[reg_len], data, data_len);
    }

    bms_error_t err = bsp_i2c_take(timeout_ms);
    if (err != BMS_OK) {
        return err;
    }

    HAL_StatusTypeDef status = HAL_I2C_Master_Transmit(&BOARD_I2C_SHARED_HANDLE,
                                                       (uint16_t)(dev_addr << 1),
                                                       tx,
                                                       (uint16_t)tx_len,
                                                       timeout_ms);
    xSemaphoreGive(s_i2c_mutex);
    return bsp_i2c_map_hal(status);
}

bms_error_t bsp_i2c_read(uint8_t dev_addr,
                         const uint8_t *reg, size_t reg_len,
                         uint8_t *data, size_t data_len,
                         uint32_t timeout_ms)
{
    if (dev_addr > 0x7FU || data == NULL || data_len == 0U) {
        return BMS_ERR_PARAM;
    }
    if (reg_len > 0U && reg == NULL) {
        return BMS_ERR_PARAM;
    }
    if (reg_len > UINT16_MAX || data_len > UINT16_MAX) {
        return BMS_ERR_OVERFLOW;
    }

    bms_error_t err = bsp_i2c_take(timeout_ms);
    if (err != BMS_OK) {
        return err;
    }

    HAL_StatusTypeDef status = HAL_OK;
    if (reg_len > 0U) {
        status = HAL_I2C_Master_Transmit(&BOARD_I2C_SHARED_HANDLE,
                                         (uint16_t)(dev_addr << 1),
                                         (uint8_t *)reg,
                                         (uint16_t)reg_len,
                                         timeout_ms);

        if (status == HAL_OK) {
            status = HAL_I2C_Master_Receive(&BOARD_I2C_SHARED_HANDLE,
                                            (uint16_t)(dev_addr << 1),
                                            data,
                                            (uint16_t)data_len,
                                            timeout_ms);
        }
    } else {
        status = HAL_I2C_Master_Receive(&BOARD_I2C_SHARED_HANDLE,
                                        (uint16_t)(dev_addr << 1),
                                        data,
                                        (uint16_t)data_len,
                                        timeout_ms);
    }

    xSemaphoreGive(s_i2c_mutex);
    return bsp_i2c_map_hal(status);
}
