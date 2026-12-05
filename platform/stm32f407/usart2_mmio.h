#ifndef STM32F407_USART2_MMIO_H
#define STM32F407_USART2_MMIO_H

#include "uart_registers.h"
#include <stdbool.h>

/* Bind USART2 register access and privileged Cortex-M4 IRQ mask operations. */
void stm32f407_bind_usart2_mmio(uart_registers_t *regs);

/* Call once at startup with exclusive ownership of a reset USART2 and its
 * NVIC interrupt disabled. Supply the actual PCLK1 in Hz and keep it fixed.
 * Enables the APB1 clock, then enables USART2_IRQn only on success.
 * An invalid divider leaves the APB1 clock enabled for a possible retry.
 */
bool stm32f407_usart2_init(uint32_t pclk1_hz, uint32_t baud);

#endif
