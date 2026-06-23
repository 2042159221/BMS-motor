/**
 * @file bms_display_service.h
 */
#ifndef BMS_DISPLAY_SERVICE_H
#define BMS_DISPLAY_SERVICE_H

#include "bms_error.h"

#ifdef __cplusplus
extern "C" {
#endif

bms_error_t bms_display_service_init(void);
bms_error_t bms_display_service_render(void);

#ifdef __cplusplus
}
#endif

#endif /* BMS_DISPLAY_SERVICE_H */
