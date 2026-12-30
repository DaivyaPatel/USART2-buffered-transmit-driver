#include "uart.h"
#include "usart_model.h"

#include <stdio.h>
#include <stdlib.h>

static bool model_config_clean(const usart_model_t *model)
{
    for (size_t i = 0; i < UART_CONFIG_COUNT; ++i) {
        if (model->config[i] != 0) {
            return false;
        }
    }
    return true;
}

int main(void)
{
    usart_model_t model;
    uart_registers_t regs = usart_model_init(&model);

    if (uart_write((const uint8_t *)"AB", 2) != 0) {
        fputs("uart_write before init must return 0.\n", stderr);
        return EXIT_FAILURE;
    }
    uart_irq_handler();
    if (model.capture_count != 0 || model.irq_masked || model.sr_read) {
        fputs("Handler before init must not touch the model.\n", stderr);
        return EXIT_FAILURE;
    }

    uart_registers_t null_regs = { 0 };
    if (uart_init(null_regs, 16000000, 9600)) {
        fputs("An all-NULL register interface must be rejected.\n", stderr);
        return EXIT_FAILURE;
    }
    uart_registers_t broken = regs;
    broken.context = NULL;
    if (uart_init(broken, 16000000, 9600)) {
        fputs("NULL context must be rejected.\n", stderr);
        return EXIT_FAILURE;
    }
    broken = regs;
    broken.write_config = NULL;
    if (uart_init(broken, 16000000, 9600)) {
        fputs("NULL write_config must be rejected.\n", stderr);
        return EXIT_FAILURE;
    }
    if (!model_config_clean(&model)) {
        fputs("Rejected inits must not write registers.\n", stderr);
        return EXIT_FAILURE;
    }

    if (!uart_init(regs, 16000000, 9600)) {
        fputs("Valid init must succeed.\n", stderr);
        return EXIT_FAILURE;
    }
    const uint8_t message[] = "AB";
    if (uart_write(message, 2) != 2) {
        fputs("Write after init must accept two bytes.\n", stderr);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
