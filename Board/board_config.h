/**
 * @file    board_config.h
 * @brief   板级电气/拓扑参数：电池串数、检流电阻、默认阈值等。
 *
 * 这些参数是“硬件事实驱动”的——只能由实板与原理图给出，业务层禁止 hardcode。
 */
#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

/* ---- 电池组拓扑 -------------------------------------------------- */
#define BOARD_CELL_COUNT                 5U      /* 5S */
#define BOARD_SHUNT_RESISTOR_MICRO_OHM   5000U   /* 5 mΩ */

/* ---- TS1 外部 NTC：MF52A103F3950 -------------------------------- */
#define BOARD_NTC_R25_OHM                10000U
#define BOARD_NTC_BETA_K                 3950U
#define BOARD_NTC_REF_MV                 3300U

/* ---- 默认保护阈值（mV / mA / 0.1°C），由 Domain 层进一步加载 ------ */
#define BOARD_CELL_OV_MV_DEFAULT         4250U
#define BOARD_CELL_UV_MV_DEFAULT         2800U
#define BOARD_OCD_MA_DEFAULT             20000   /* 放电过流阈值 */
#define BOARD_SCD_MA_DEFAULT             60000   /* 短路阈值 */
#define BOARD_OT_DECI_C_DEFAULT          600     /* 60.0 °C */
#define BOARD_UT_DECI_C_DEFAULT          (-100)  /* -10.0 °C */

#endif /* BOARD_CONFIG_H */
