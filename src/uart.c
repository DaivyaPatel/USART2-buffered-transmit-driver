#include "uart.h"
#include "uart_baud.h"

typedef struct {
    uart_registers_t regs;
    uint8_t tx[8];
    uint8_t head;
    uint8_t tail;
    uint8_t count;
    bool initialized;
} uart_state_t;

static uart_state_t uart;

static bool uart_regs_complete(const uart_registers_t *regs)
{
    return regs != NULL && regs->context != NULL &&
           regs->read_sr != NULL && regs->read_cr1 != NULL &&
           regs->write_config != NULL && regs->write_dr != NULL &&
           regs->save_and_mask_irq != NULL && regs->restore_irq != NULL;
}

bool uart_init(uart_registers_t regs, uint32_t pclk1_hz, uint32_t baud)
{
    if (!uart_regs_complete(&regs)) {
        return false;
    }

    uint16_t divider = uart_brr_16x(pclk1_hz, baud);
    if (divider == 0) {
        return false;
    }

    uart = (uart_state_t){ .regs = regs, .initialized = true };
    regs.write_config(regs.context, UART_CONFIG_CR2, 0);
    regs.write_config(regs.context, UART_CONFIG_CR3, 0);
    regs.write_config(regs.context, UART_CONFIG_BRR, divider);
    regs.write_config(regs.context, UART_CONFIG_CR1, UART_CR1_UE | UART_CR1_TE);
    return true;
}

size_t uart_write(const uint8_t *data, size_t len)
{
    if (len == 0) {
        return 0;
    }
    if (!uart.initialized) {
        return 0;
    }

    const uart_registers_t *regs = &uart.regs;
    uart_irq_state_t saved = regs->save_and_mask_irq(regs->context);
    size_t free_slots = sizeof uart.tx - uart.count;
    size_t accepted = len < free_slots ? len : free_slots;
    for (size_t i = 0; i < accepted; ++i) {
        uart.tx[uart.head] = data[i];
        uart.head = (uart.head + 1u) % sizeof uart.tx;
    }
    if (accepted != 0) {
        /* If the ISR already drained and disarmed the queue, rearm it here.
         * The mask keeps the ISR from running between publication and arming.
         * An already-high TXE can request service as soon as IRQs are unmasked.
         */
        uart.count += (uint8_t)accepted;
        uint32_t cr1 = regs->read_cr1(regs->context);
        regs->write_config(regs->context, UART_CONFIG_CR1, cr1 | UART_CR1_TXEIE);
    }
    regs->restore_irq(regs->context, saved);
    return accepted;
}

void uart_irq_handler(void)
{
    if (!uart.initialized) {
        return;
    }

    const uart_registers_t *regs = &uart.regs;
    uint32_t sr = regs->read_sr(regs->context);
    uint32_t cr1 = regs->read_cr1(regs->context);
    if ((sr & UART_SR_TXE) == 0 || (cr1 & UART_CR1_TXEIE) == 0) {
        return;
    }

    if (uart.count != 0) {
        regs->write_dr(regs->context, uart.tx[uart.tail]);
        uart.tail = (uart.tail + 1u) % sizeof uart.tx;
        --uart.count;
    }
    /* If the foreground writer queued another byte first, count includes it
     * and TXEIE stays armed. Foreground code cannot preempt this handler.
     */
    if (uart.count == 0) {
        regs->write_config(regs->context, UART_CONFIG_CR1, cr1 & ~UART_CR1_TXEIE);
    }
}
