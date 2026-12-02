#ifndef UART_H
#define UART_H

#include "uart_registers.h"
#include <stdbool.h>
#include <stddef.h>

/* Initialize the single USART2 transmitter for 8N1 with 16x oversampling.
 * Call at startup with the peripheral clock enabled, USART2 in reset state
 * and its NVIC interrupt disabled. Supply a complete register interface;
 * its context must remain valid throughout driver use.
 * Supply the actual APB1 peripheral clock in Hz and keep it fixed during use.
 * Returns false before any register write if the baud divider is invalid.
 */
bool uart_init(uart_registers_t regs, uint32_t pclk1_hz, uint32_t baud);

/* After successful initialization, call from one foreground writer.
 * Copy as many leading bytes as fit and return that count without waiting.
 * Supply len readable bytes; data may be NULL when len is zero.
 * On return, the accepted bytes may be overwritten or released. For a
 * partial write, retain the remaining bytes and retry from data + accepted.
 */
size_t uart_write(const uint8_t *data, size_t len);

/* Call from the USART2 interrupt entry after initialization. Service at most
 * one queued byte and disable TXEIE as soon as the queue becomes empty.
 */
void uart_irq_handler(void);

#endif
