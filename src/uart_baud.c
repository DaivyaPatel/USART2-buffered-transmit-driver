#include "uart_baud.h"

uint16_t uart_brr_16x(uint32_t pclk1_hz, uint32_t baud)
{
    if (baud == 0 || pclk1_hz < UINT64_C(16) * baud) {
        return 0;
    }

    /* RM0090: BRR encodes 16 * USARTDIV. Round to nearest, ties up. */
    uint64_t divider = ((uint64_t)pclk1_hz + baud / 2u) / baud;
    if (divider > UINT16_MAX) {
        return 0;
    }
    return (uint16_t)divider;
}
