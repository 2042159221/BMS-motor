/**
 * @file fixed_point.h
 * @brief 项目内统一的定点 / 单位约定（避免到处出现魔法数）。
 */
#ifndef BMS_FIXED_POINT_H
#define BMS_FIXED_POINT_H

#include <stdint.h>

/* 单体电压：单位 mV，范围 0..5000 */
typedef uint16_t millivolt_t;
/* 包电流：单位 mA，带符号，充电为正 */
typedef int32_t  milliamp_t;
/* 温度：单位 0.1°C */
typedef int16_t  decicelsius_t;
/* SOC：单位 1%，0..100 */
typedef uint8_t  soc_percent_t;

#endif /* BMS_FIXED_POINT_H */
