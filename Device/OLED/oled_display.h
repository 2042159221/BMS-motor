/**
 * @file oled_display.h
 * @brief OLED 设备层对外接口。上层只依赖文本显示能力，不直接依赖遗留 Int_OLED API。
 */
#ifndef DEVICE_OLED_DISPLAY_H
#define DEVICE_OLED_DISPLAY_H

#include <stdint.h>
#include "bms_error.h"

#ifdef __cplusplus
extern "C" {
#endif

bms_error_t oled_display_init(void);
bms_error_t oled_display_clear(void);
bms_error_t oled_display_show_text(uint8_t x, uint8_t y, const char *text, uint8_t font_size);
bms_error_t oled_display_refresh(void);

#ifdef __cplusplus
}
#endif

#endif /* DEVICE_OLED_DISPLAY_H */
