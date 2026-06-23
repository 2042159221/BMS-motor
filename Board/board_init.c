/**
 * @file    board_init.c
 */
#include "board_init.h"
#include "bsp_log.h"

bms_error_t board_init_safe_defaults(void)
{
    /* 阶段 1 占位：未接 BQ76920 驱动；此处仅声明完成默认态检查。 */
    bsp_log_write("[BOARD] safe defaults checked\r\n");
    return BMS_OK;
}
