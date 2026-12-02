#include "uart.h"
#include "usart_model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void service_irq(void *context)
{
    (void)context;
    uart_irq_handler();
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

    if (!model.irq_masked || regs.read_cr1(regs.context) != (initial_cr1 | UART_CR1_TXEIE) ||
        usart_model_dispatch_tx_irq(&model, service_irq, NULL) || model.capture_count != 0) {
        fputs("Write must arm TXEIE and preserve the caller's interrupt mask.\n", stderr);
        return EXIT_FAILURE;
    }
    regs.restore_irq(regs.context, saved);
    /* Simulate a handler entry with queued data but its source disabled. */
    regs.write_config(regs.context, UART_CONFIG_CR1, initial_cr1);
    uart_irq_handler();
    if (model.capture_count != 0) {
        fputs("A disabled TXE interrupt must leave DR alone.\n", stderr);
        return EXIT_FAILURE;
    }
    regs.write_config(regs.context, UART_CONFIG_CR1, initial_cr1 | UART_CR1_TXEIE);

    const uint8_t expected[] = { 'A', 0, 'B' };
    for (size_t i = 0; i < sizeof expected; ++i) {
        if (!usart_model_dispatch_tx_irq(&model, service_irq, NULL) ||
            model.capture_count != i + 1 || model.capture[i] != expected[i]) {
            fprintf(stderr, "Expected original queued byte at offset %zu.\n", i);
            return EXIT_FAILURE;
        }
        /* DR stays busy until the model advances. */
        uart_irq_handler();
        if (model.error != USART_MODEL_OK || model.capture_count != i + 1) {
            fputs("Repeated entry wrote to a busy DR.\n", stderr);
            return EXIT_FAILURE;
        }
        if (i + 1 < sizeof expected &&
            (!usart_model_load_shift_register(&model) || !usart_model_finish_frame(&model))) {
            fputs("Could not advance the transmitter to the next byte.\n", stderr);
            return EXIT_FAILURE;
        }
    }
    if (regs.read_cr1(regs.context) != initial_cr1) {
        fputs("Final dequeue must disarm TXEIE and preserve other CR1 bits.\n", stderr);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
