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
    const uint8_t message[] = "ABCDEFGHIJK";
    const size_t length = sizeof message - 1;
    usart_model_t model;
    uart_registers_t regs = usart_model_init(&model);
    if (!uart_init(regs, 16000000, 9600)) {
        return EXIT_FAILURE;
    }
    size_t first = uart_write(message, 8);
    if (first != 8) {
        fprintf(stderr, "Initial fill accepted %zu bytes.\n", first);
        return EXIT_FAILURE;
    }
    for (size_t i = 0; i < length; ++i) {
        if (i == 3) {
            size_t refill = uart_write(message + first, length - first);
            printf("Captured before refill: %zu; accepted on refill: %zu\n",
                   model.capture_count, refill);
            if (refill != length - first || model.capture_count != i) {
                return EXIT_FAILURE;
            }
        }
        if (!usart_model_dispatch_tx_irq(&model, service_irq, NULL) ||
            model.capture_count != i + 1 || model.capture[i] != message[i]) {
            fprintf(stderr, "FIFO order or dispatch failed at byte %zu.\n", i + 1);
            return EXIT_FAILURE;
        }
        if (!usart_model_load_shift_register(&model) || !usart_model_finish_frame(&model)) {
            fprintf(stderr, "Frame %zu failed to advance.\n", i + 1);
            return EXIT_FAILURE;
        }
    }
    if (model.error != USART_MODEL_OK || (regs.read_cr1(regs.context) & UART_CR1_TXEIE) ||
        model.capture_count != length || memcmp(model.capture, message, length) != 0) {
        fputs("Expected a drained queue and a complete FIFO capture.\n", stderr);
        return EXIT_FAILURE;
    }
    printf("DR capture: ");
    fwrite(model.capture, 1, model.capture_count, stdout);
    putchar('\n');
    return EXIT_SUCCESS;
}
