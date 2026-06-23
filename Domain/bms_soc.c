/**
 * @file bms_soc.c
 * @brief 简化的 OCV->SOC 线性近似，后续扩展温度补偿与库仑积分。
 *        曲线参数后续应从 EEPROM 加载，这里先 hardcode。
 */
#include "bms_soc.h"

soc_percent_t bms_soc_from_ocv(millivolt_t cell_mv_avg, decicelsius_t temp_dc)
{
    (void)temp_dc;
    if (cell_mv_avg >= 4150) return 100;
    if (cell_mv_avg <= 3000) return 0;
    /* 3000..4150 -> 0..100 线性 */
    uint32_t num = (uint32_t)(cell_mv_avg - 3000) * 100U;
    return (soc_percent_t)(num / 1150U);
}
