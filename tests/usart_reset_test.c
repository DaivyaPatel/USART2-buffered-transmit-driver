#include "usart_model.h"

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    usart_model_t model;
    uart_registers_t regs = usart_model_init(&model);
    if (regs.read_sr(regs.context) != 0x00C0u || regs.read_cr1(regs.context) != 0) {
        fputs("Reset requires idle TX flags and disabled controls.\n", stderr);
        return EXIT_FAILURE;
    }

    regs.write_config(regs.context, UART_CONFIG_BRR, 0x0683u);
    regs.write_config(regs.context, UART_CONFIG_CR1, UART_CR1_UE | UART_CR1_TE);
    regs.write_config(regs.context, UART_CONFIG_CR2, 0x2000u);
    regs.write_config(regs.context, UART_CONFIG_CR3, 0x0100u);
    if (regs.read_cr1(regs.context) != 0x2008u ||
        model.config[UART_CONFIG_BRR] != 0x0683u ||
        model.config[UART_CONFIG_CR2] != 0x2000u ||
        model.config[UART_CONFIG_CR3] != 0x0100u) {
        fputs("Configuration writes must reach the selected register.\n", stderr);
        return EXIT_FAILURE;
    }

    regs = usart_model_init(&model);
    if (regs.read_cr1(regs.context) != 0 || model.config[UART_CONFIG_BRR] != 0 ||
        model.config[UART_CONFIG_CR2] != 0 || model.config[UART_CONFIG_CR3] != 0) {
        fputs("Reset must clear prior configuration.\n", stderr);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
