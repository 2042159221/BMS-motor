/**
 * @file    bms_error.h
 * @brief   BMS 全工程统一错误码。
 *
 * 设计要点：
 *   - 错误码贯穿 BSP → Device → Service → Domain → App。
 *   - 0 永远表示 OK；负值由各层私有错误细化；正值预留给业务。
 *   - 不依赖 HAL，便于在 PC 侧单元测试中复用。
 */
#ifndef BMS_ERROR_H
#define BMS_ERROR_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BMS_OK              = 0,
    BMS_ERR_PARAM       = -1,
    BMS_ERR_TIMEOUT     = -2,
    BMS_ERR_BUSY        = -3,
    BMS_ERR_NACK        = -4,
    BMS_ERR_CRC         = -5,
    BMS_ERR_NOT_READY   = -6,
    BMS_ERR_NOT_FOUND   = -7,
    BMS_ERR_OVERFLOW    = -8,
    BMS_ERR_STATE       = -9,
    BMS_ERR_HW          = -10,
    BMS_ERR_UNSUPPORTED = -11,
    BMS_ERR_PROTECTED   = -12  /* 由 Domain 保护策略拒绝 */
} bms_error_t;

#ifdef __cplusplus
}
#endif

#endif /* BMS_ERROR_H */
