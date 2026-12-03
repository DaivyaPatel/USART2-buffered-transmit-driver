#ifndef STM32F407_USART2_MMIO_H
#define STM32F407_USART2_MMIO_H

#include "uart_registers.h"

/* Bind USART2 register access and privileged Cortex-M4 IRQ mask operations. */
void stm32f407_bind_usart2_mmio(uart_registers_t *regs);

#endif
