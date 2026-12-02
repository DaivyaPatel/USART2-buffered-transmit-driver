#include "uart.h"
#include "usart_model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void count_irq(void *context)
{
    unsigned *calls = context;
    ++*calls;
}

int main(void)
{
    usart_model_t model;
    uart_registers_t regs = usart_model_init(&model);
    if (!uart_init(regs, 16000000, 9600)) {
        return EXIT_FAILURE;
    }

    uint32_t initial_cr1 = regs.read_cr1(regs.context);
    uart_irq_state_t saved = regs.save_and_mask_irq(regs.context);
    uint8_t payload[] = { 'A', 0, 'B' };
    if (uart_write(payload, sizeof payload) != sizeof payload) {
        fputs("Expected all three stack-buffer bytes to fit.\n", stderr);
        return EXIT_FAILURE;
    }
    memset(payload, 0xFF, sizeof payload);

    unsigned calls = 0;
    if (!model.irq_masked || regs.read_cr1(regs.context) != (initial_cr1 | UART_CR1_TXEIE) ||
        usart_model_dispatch_tx_irq(&model, count_irq, &calls) || calls != 0) {
        fputs("Write must arm TXEIE and preserve the caller's interrupt mask.\n", stderr);
        return EXIT_FAILURE;
    }
    regs.restore_irq(regs.context, saved);
    if (!usart_model_dispatch_tx_irq(&model, count_irq, &calls) || calls != 1 ||
        model.capture_count != 0 || model.error != USART_MODEL_OK) {
        fputs("Expected one eligible interrupt and no DR write by the producer.\n", stderr);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
