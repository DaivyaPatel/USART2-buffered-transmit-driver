#include "uart_baud.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    static const struct {
        uint32_t pclk1_hz;
        uint32_t baud;
        uint16_t expected;
    } cases[] = {
        {16000000, 9600, 0x0683},
        {16000000, 1000000, 0x0010},
        {15999999, 1000000, 0},      /* Below 16x before rounding. */
        {31499, 1000, 0x001F},
        {31500, 1000, 0x0020},       /* Half step carries into mantissa. */
        {1666, 101, 0x0010},        /* Odd baud has no exact half step. */
        {1667, 101, 0x0011},
        {65535, 1, 0xFFFF},
        {65535499, 1000, 0xFFFF},
        {65535500, 1000, 0},         /* Rounds beyond the register width. */
        {0, 9600, 0},
        {16000000, 0, 0},
        {UINT32_MAX, 100000, 42950}, /* Adding half the baud would overflow. */
        {UINT32_MAX, UINT32_MAX / 16u, 0x0010},
        {UINT32_MAX, UINT32_MAX / 16u + 1u, 0},
        {UINT32_MAX, 1, 0},
        {UINT32_MAX, UINT32_MAX, 0}
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        uint16_t actual = uart_brr_16x(cases[i].pclk1_hz, cases[i].baud);
        if (actual != cases[i].expected) {
            fprintf(stderr, "PCLK1=%" PRIu32 " baud=%" PRIu32
                    " expected BRR=0x%04X, got 0x%04X\n",
                    cases[i].pclk1_hz, cases[i].baud,
                    (unsigned)cases[i].expected, (unsigned)actual);
            return EXIT_FAILURE;
        }
    }
    return EXIT_SUCCESS;
}
