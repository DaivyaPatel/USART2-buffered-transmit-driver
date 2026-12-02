#include "uart.h"
#include "usart_model.h"

#include <stdio.h>
#include <stdlib.h>

static void (*model_write_config)(void *, uart_config_register_t, uint32_t);

static void check_arming(void *context, uart_config_register_t reg, uint32_t value)
{
    usart_model_t *model = context;
    if (reg == UART_CONFIG_CR1 && (value & UART_CR1_TXEIE) && !model->irq_masked) {
        fputs("Enabling TXEIE requires the writer's critical section.\n", stderr);
        exit(EXIT_FAILURE);
    }
    model_write_config(context, reg, value);
}

int main(void)
{
    usart_model_t model;
    uart_registers_t regs = usart_model_init(&model);
    model_write_config = regs.write_config;
    regs.write_config = check_arming;
    if (!uart_init(regs, 16000000, 9600)) {
        return EXIT_FAILURE;
    }
    uint32_t initial_cr1 = regs.read_cr1(regs.context);
    if (uart_write(NULL, 0) != 0 || regs.read_cr1(regs.context) != initial_cr1) {
        fputs("An empty write must leave the transmitter idle.\n", stderr);
        return EXIT_FAILURE;
    }

    const uint8_t payload[] = "ABCDEFGHIJ";
    if (uart_write(payload, sizeof payload - 1) != 8 ||
        uart_write(payload + 8, 2) != 0) {
        fputs("Expected eight bytes accepted, then zero while full.\n", stderr);
        return EXIT_FAILURE;
    }
    if (regs.read_cr1(regs.context) != (initial_cr1 | UART_CR1_TXEIE) ||
        model.capture_count != 0 || model.error != USART_MODEL_OK || model.irq_masked) {
        fputs("Expected TXEIE armed, caller mask restored, and no DR writes.\n", stderr);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
