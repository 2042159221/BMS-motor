#include "bsp_spi.h"

bms_error_t bsp_spi_init(void) { return BMS_OK; }
bms_error_t bsp_spi_xfer(const uint8_t *tx, uint8_t *rx, size_t len, uint32_t timeout_ms)
{
    (void)tx; (void)rx; (void)len; (void)timeout_ms;
    return BMS_ERR_NOT_READY;
}
