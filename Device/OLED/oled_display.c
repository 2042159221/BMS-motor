#include <stddef.h>
#include "oled_display.h"

#ifndef BMS_OLED_BACKEND_ENABLED
#define BMS_OLED_BACKEND_ENABLED 0
#endif

#if BMS_OLED_BACKEND_ENABLED
#include "Int_OLED.h"
#endif

bms_error_t oled_display_init(void)
{
#if BMS_OLED_BACKEND_ENABLED
    return Inf_OLED_Init();
#else
    return BMS_ERR_NOT_READY;
#endif
}

bms_error_t oled_display_clear(void)
{
#if BMS_OLED_BACKEND_ENABLED
    if (!Inf_OLED_IsReady()) {
        return Inf_OLED_GetStatus();
    }

    Inf_OLED_Clear();
    return Inf_OLED_GetStatus();
#else
    return BMS_ERR_NOT_READY;
#endif
}

bms_error_t oled_display_show_text(uint8_t x, uint8_t y, const char *text, uint8_t font_size)
{
#if BMS_OLED_BACKEND_ENABLED
    if (text == NULL) {
        return BMS_ERR_PARAM;
    }
    if (!Inf_OLED_IsReady()) {
        return Inf_OLED_GetStatus();
    }

    Inf_OLED_ShowString(x, y, (const uint8_t *)text, font_size, 1);
    return Inf_OLED_GetStatus();
#else
    (void)x;
    (void)y;
    (void)text;
    (void)font_size;
    return BMS_ERR_NOT_READY;
#endif
}

bms_error_t oled_display_refresh(void)
{
#if BMS_OLED_BACKEND_ENABLED
    if (!Inf_OLED_IsReady()) {
        return Inf_OLED_GetStatus();
    }

    Inf_OLED_Refresh();
    return Inf_OLED_GetStatus();
#else
    return BMS_ERR_NOT_READY;
#endif
}
