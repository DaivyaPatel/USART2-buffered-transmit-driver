#ifndef STM32F407_USART2_MMIO_H
#define STM32F407_USART2_MMIO_H

#include "uart_registers.h"

/* Bind only the register operations. Platform startup supplies the two IRQ
 * callbacks before passing this interface to uart_init().
 */
void stm32f407_bind_usart2_mmio(uart_registers_t *regs);

#endif
