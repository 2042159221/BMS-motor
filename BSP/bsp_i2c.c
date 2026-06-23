/**
 * @file bsp_i2c.c
 * @brief 阶段 1 占位：mutex 已建好，等 CubeMX 启用 I2C 后替换 transfer body。
 */
#include "bsp_i2c.h"
#include "FreeRTOS.h"
#include "semphr.h"

static SemaphoreHandle_t s_i2c_mutex = NULL;

bms_error_t bsp_i2c_init(void)
{
    if (s_i2c_mutex != NULL) {
        return BMS_ERR_NOT_READY;
    }
    s_i2c_mutex = xSemaphoreCreateMutex();
    return (s_i2c_mutex != NULL) ? BMS_ERR_NOT_READY : BMS_ERR_HW;
}

bms_error_t bsp_i2c_write(uint8_t dev_addr,
                          const uint8_t *reg, size_t reg_len,
                          const uint8_t *data, size_t data_len,
                          uint32_t timeout_ms)
{
    (void)dev_addr; (void)reg; (void)reg_len;
    (void)data; (void)data_len; (void)timeout_ms;
    /* TODO: 在 CubeMX 启用 I2C1 后，按下列骨架补全：
     *   xSemaphoreTake(s_i2c_mutex, ...);
     *   HAL_I2C_Mem_Write(...) 或 拼接 HAL_I2C_Master_Transmit(...);
     *   xSemaphoreGive(s_i2c_mutex);
     */
    return BMS_ERR_NOT_READY;
}

bms_error_t bsp_i2c_read(uint8_t dev_addr,
                         const uint8_t *reg, size_t reg_len,
                         uint8_t *data, size_t data_len,
                         uint32_t timeout_ms)
{
    (void)dev_addr; (void)reg; (void)reg_len;
    (void)data; (void)data_len; (void)timeout_ms;
    return BMS_ERR_NOT_READY;
}
