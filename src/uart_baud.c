#include "uart_baud.h"

uint16_t uart_brr_16x(uint32_t pclk1_hz, uint32_t baud)
{
    if (baud == 0) {
        return 0;
    }

    /* RM0090: BRR encodes 16 * USARTDIV. Reject ratios below 16 before rounding. */
    uint32_t divider = pclk1_hz / baud;
    if (divider < 16u || divider > UINT16_MAX) {
        return 0;
    }

    /* Round to nearest, ties up, without doubling the remainder. */
    uint32_t remainder = pclk1_hz % baud;
    if (remainder >= baud - remainder) {
        ++divider;
    }
    return divider <= UINT16_MAX ? (uint16_t)divider : 0;
}
