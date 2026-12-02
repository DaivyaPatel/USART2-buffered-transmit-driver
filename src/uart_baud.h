#ifndef UART_BAUD_H
#define UART_BAUD_H

#include <stdint.h>

/* For OVER8 = 0 and a fixed PCLK1 in Hz. Zero means the requested divider
 * cannot be encoded. Valid BRR values range from 0x0010 to 0xFFFF.
 */
uint16_t uart_brr_16x(uint32_t pclk1_hz, uint32_t baud);

#endif
