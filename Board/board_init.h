/**
 * @file    board_init.h
 */
#ifndef BOARD_INIT_H
#define BOARD_INIT_H

#include "bms_error.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * 板级安全默认态校验：
 *   - 上电后应保证 CHG/DSG MOS 处于关断（由 BQ76920 默认态保证；当前驱动未上线，
 *     此函数仅做占位与日志输出）。
 */
bms_error_t board_init_safe_defaults(void);

#ifdef __cplusplus
}
#endif

#endif /* BOARD_INIT_H */
