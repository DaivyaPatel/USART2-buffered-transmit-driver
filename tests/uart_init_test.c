#include "uart.h"
#include "usart_model.h"

#include <stdio.h>
#include <stdlib.h>

/* Observe writes before forwarding them to the existing host model. */
static const struct {
    uart_config_register_t reg;
    uint32_t value;
} expected[] = {
    { UART_CONFIG_CR2, 0 },
    { UART_CONFIG_CR3, 0 },
    { UART_CONFIG_BRR, 0x0683 },
    { UART_CONFIG_CR1, 0x2008 }
};

static size_t writes;
static void (*model_write)(void *, uart_config_register_t, uint32_t);

static void observe_write(void *context, uart_config_register_t reg, uint32_t value)
{
    if (writes >= sizeof expected / sizeof expected[0] ||
        reg != expected[writes].reg || value != expected[writes].value) {
        fprintf(stderr, "Unexpected configuration write at step %zu.\n", writes + 1);
        exit(EXIT_FAILURE);
    }
    ++writes;
    model_write(context, reg, value);
}

int main(void)
{
    usart_model_t model;
    uart_registers_t regs = usart_model_init(&model);
    model_write = regs.write_config;
    regs.write_config = observe_write;
    if (!uart_init(regs, 16000000, 9600) || writes != sizeof expected / sizeof expected[0] ||
        model.capture_count != 0 || model.sr != (UART_SR_TXE | UART_SR_TC)) {
        fputs("Expected successful startup with the transmitter idle.\n", stderr);
        return EXIT_FAILURE;
    }

    static const struct {
        uint32_t clock_hz, baud;
    } invalid[] = { {0, 9600}, {16000000, 0}, {15999999, 1000000}, {65536, 1} };
    for (size_t i = 0; i < sizeof invalid / sizeof invalid[0]; ++i) {
        regs = usart_model_init(&model);
        regs.write_config = observe_write;
        writes = 0;
        if (uart_init(regs, invalid[i].clock_hz, invalid[i].baud) ||
            writes != 0 || model.capture_count != 0) {
            fprintf(stderr, "Invalid divider case %zu must fail before writing.\n", i);
            return EXIT_FAILURE;
        }
    }
    return EXIT_SUCCESS;
}
