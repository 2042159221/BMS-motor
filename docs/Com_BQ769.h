#ifndef __COM_BQ769__
#define __COM_BQ769__

#include "main.h"

/**
 * @brief 电压转换为温度
 * 
 * @param uiADCV 
 * @return int16_t 
 */
int16_t Com_BQ769_TempChange(uint16_t uiADCV);

/**
 * @brief 单一节电池电压转换为SOC
 * 
 * @param fVol 电压,单位是mV
 * @return float 
 */
float Com_BQ769_VolToSoc(uint16_t fVol);

#endif // __COM_BQ769__
