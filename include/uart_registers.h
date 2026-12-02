#ifndef UART_REGISTERS_H
#define UART_REGISTERS_H

#include <stdint.h>

/* RM0090 USART_SR and USART_CR1 fields used for transmission. */
#define UART_SR_TC     (UINT32_C(1) << 6)
#define UART_SR_TXE    (UINT32_C(1) << 7)
#define UART_CR1_TE    (UINT32_C(1) << 3)
#define UART_CR1_TCIE  (UINT32_C(1) << 6)
#define UART_CR1_TXEIE (UINT32_C(1) << 7)
#define UART_CR1_UE    (UINT32_C(1) << 13)

/* Logical write selectors, independent of the target's MMIO offsets. */
typedef enum {
    UART_CONFIG_BRR,
    UART_CONFIG_CR1,
    UART_CONFIG_CR2,
    UART_CONFIG_CR3,
    UART_CONFIG_COUNT
} uart_config_register_t;

typedef uint32_t uart_irq_state_t;

/* The caller owns the context and keeps it alive throughout driver use.
 * A driver backend supplies all operations. Restore the token returned by
 * save_and_mask_irq on the same context to preserve the caller's IRQ state.
 */
typedef struct {
    void *context;
    uint32_t (*read_sr)(void *context);
    uint32_t (*read_cr1)(void *context);
    void (*write_config)(void *context, uart_config_register_t reg, uint32_t value);
    void (*write_dr)(void *context, uint8_t byte);
    uart_irq_state_t (*save_and_mask_irq)(void *context);
    void (*restore_irq)(void *context, uart_irq_state_t saved);
} uart_registers_t;

#endif
