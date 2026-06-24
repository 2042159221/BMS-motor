#include <stdint.h>
#include <stdio.h>
#include "crc8.h"

static int expect_crc(const char *name, const uint8_t *data, unsigned len, uint8_t expected)
{
    uint8_t got = crc8_calc(data, len);
    if (got != expected) {
        printf("%s: expected 0x%02X got 0x%02X\n", name, expected, got);
        return 1;
    }
    return 0;
}

int main(void)
{
    int failed = 0;

    static const uint8_t crc8_atm_check[] = {
        '1', '2', '3', '4', '5', '6', '7', '8', '9'
    };
    static const uint8_t bq_write_cc_cfg[] = { 0x10U, 0x0BU, 0x19U };
    static const uint8_t bq_read_first[] = { 0x11U, 0x19U };
    static const uint8_t bq_read_next[] = { 0x34U };

    failed |= expect_crc("crc8-atm-check", crc8_atm_check, sizeof(crc8_atm_check), 0xF4U);
    failed |= expect_crc("bq-write-cc-cfg", bq_write_cc_cfg, sizeof(bq_write_cc_cfg), 0x7AU);
    failed |= expect_crc("bq-read-first-byte", bq_read_first, sizeof(bq_read_first), 0x0DU);
    failed |= expect_crc("bq-read-next-byte", bq_read_next, sizeof(bq_read_next), 0x8CU);

    return failed;
}
