#ifndef UART_H
#define UART_H

#include "uart_registers.h"
#include <stdbool.h>

/* Initialize the single USART2 transmitter for 8N1 with 16x oversampling.
 * Call at startup with the peripheral clock enabled, USART2 in reset state
 * and its NVIC interrupt disabled. Supply a complete register interface;
 * its context must remain valid throughout driver use.
 * Supply the actual APB1 peripheral clock in Hz and keep it fixed during use.
 * Returns false before any register write if the baud divider is invalid.
 */
bool uart_init(uart_registers_t regs, uint32_t pclk1_hz, uint32_t baud);

#endif
