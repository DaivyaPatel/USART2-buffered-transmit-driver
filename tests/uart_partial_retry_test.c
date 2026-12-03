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

static bool drain(usart_model_t *model, size_t queued)
{
    for (size_t i = 0; i < queued; ++i) {
        if (!usart_model_dispatch_tx_irq(model, service_irq, NULL) ||
            !usart_model_load_shift_register(model) || !usart_model_finish_frame(model)) {
            fprintf(stderr, "Drain stalled at byte %zu of %zu.\n", i + 1, queued);
            return false;
        }
    }
    return model->error == USART_MODEL_OK && !(model->config[UART_CONFIG_CR1] & UART_CR1_TXEIE);
}

int main(void)
{
    const uint8_t message[] = "ABCDEFGHIJ";
    const size_t length = sizeof message - 1;
    usart_model_t model;
    uart_registers_t regs = usart_model_init(&model);
    if (!uart_init(regs, 16000000, 9600)) {
        return EXIT_FAILURE;
    }

    size_t accepted = uart_write(message, length);
    if (accepted != 8) {
        fprintf(stderr, "Initial write accepted %zu of %zu bytes.\n", accepted, length);
        return EXIT_FAILURE;
    }
    size_t while_full = uart_write(message + accepted, length - accepted);
    if (while_full != 0 || !drain(&model, accepted) || model.capture_count != accepted ||
        memcmp(model.capture, message, accepted) != 0) {
        fprintf(stderr, "Full-queue retry accepted %zu; prefix capture length %zu.\n",
                while_full, model.capture_count);
        return EXIT_FAILURE;
    }
    size_t retried = uart_write(message + accepted, length - accepted);
    if (retried != length - accepted || !drain(&model, retried) ||
        model.capture_count != length || memcmp(model.capture, message, length) != 0) {
        fprintf(stderr, "Suffix retry accepted %zu; complete capture length %zu.\n",
                retried, model.capture_count);
        return EXIT_FAILURE;
    }
    printf("Accepted counts: %zu, %zu, %zu\nDR capture: ", accepted, while_full, retried);
    fwrite(model.capture, 1, model.capture_count, stdout);
    putchar('\n');
    return EXIT_SUCCESS;
}
