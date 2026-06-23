#include "bms_display_service.h"
#include "bms_sample_service.h"
#include "bsp_log.h"
#include "oled_display.h"
#include <stdio.h>

static bms_error_t s_display_backend = BMS_ERR_NOT_READY;

static bms_error_t render_oled(const bms_snapshot_t *s)
{
    char line0[22];
    char line1[22];
    char line2[22];
    char line3[22];

    (void)snprintf(line0, sizeof(line0), "V:%u P:%lumV",
                   (unsigned)s->valid, (unsigned long)s->pack_mv);
    (void)snprintf(line1, sizeof(line1), "I:%ldmA SOC:%u%%",
                   (long)s->current_ma, (unsigned)s->soc);
    (void)snprintf(line2, sizeof(line2), "T:%d.%dC ST:%u",
                   (int)(s->temp_dc / 10), (int)(s->temp_dc % 10),
                   (unsigned)s->state);
    (void)snprintf(line3, sizeof(line3), "F:%08lX",
                   (unsigned long)s->fault_flags);

    bms_error_t err = oled_display_clear();
    if (err != BMS_OK) return err;

    err = oled_display_show_text(0, 0, line0, 8);
    if (err != BMS_OK) return err;
    err = oled_display_show_text(0, 12, line1, 8);
    if (err != BMS_OK) return err;
    err = oled_display_show_text(0, 24, line2, 8);
    if (err != BMS_OK) return err;
    err = oled_display_show_text(0, 36, line3, 8);
    if (err != BMS_OK) return err;

    return oled_display_refresh();
}

bms_error_t bms_display_service_init(void)
{
    s_display_backend = oled_display_init();
    if (s_display_backend == BMS_OK) {
        bsp_log_write("[DISP] OLED ready\r\n");
    } else {
        bsp_log_write("[DISP] OLED not ready, fallback to UART\r\n");
    }
    return BMS_OK;
}

bms_error_t bms_display_service_render(void)
{
    bms_snapshot_t s;
    bms_sample_service_get_snapshot(&s);

    if (s_display_backend == BMS_OK) {
        bms_error_t err = render_oled(&s);
        if (err == BMS_OK) {
            return BMS_OK;
        }
        s_display_backend = err;
        bsp_log_write("[DISP] OLED runtime error, fallback to UART\r\n");
    }

    char line[96];
    int n = snprintf(line, sizeof(line),
                     "[DISP] v=%u pack=%umV I=%ldmA T=%d.%dC SOC=%u%% st=%u flt=0x%lx\r\n",
                     (unsigned)s.valid, (unsigned)s.pack_mv,
                     (long)s.current_ma,
                     (int)(s.temp_dc / 10), (int)(s.temp_dc % 10),
                     (unsigned)s.soc, (unsigned)s.state,
                     (unsigned long)s.fault_flags);
    if (n > 0) bsp_log_write_n(line, (size_t)n);
    return BMS_OK;
}
