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
    const uint8_t message[] = { 'X', 'Y' };
    usart_model_t model;
    uart_registers_t regs = usart_model_init(&model);
    if (!uart_init(regs, 16000000, 9600) || regs.read_cr1(regs.context) & UART_CR1_TCIE ||
        uart_write(message, sizeof message) != sizeof message ||
        (regs.read_cr1(regs.context) & UART_CR1_TCIE) != 0) {
        fputs("Expected XY queued with completion interrupts disabled.\n", stderr);
        return EXIT_FAILURE;
    }
    if (!usart_model_dispatch_tx_irq(&model, service_irq, NULL) ||
        model.capture_count != 1 || model.capture[0] != 'X' ||
        !usart_model_load_shift_register(&model)) {
        fputs("Expected X in the shift register.\n", stderr);
        return EXIT_FAILURE;
    }

    bool txe = (model.sr & UART_SR_TXE) != 0;
    bool tc = (model.sr & UART_SR_TC) != 0;
    uint32_t cr1 = regs.read_cr1(regs.context);
    printf("Before second dispatch: TXE=%d TC=%d TXEIE=%d TCIE=%d\n",
           txe, tc, (cr1 & UART_CR1_TXEIE) != 0, (cr1 & UART_CR1_TCIE) != 0);
    if (!txe || tc || (cr1 & (UART_CR1_TXEIE | UART_CR1_TCIE)) != UART_CR1_TXEIE ||
        !usart_model_dispatch_tx_irq(&model, service_irq, NULL) ||
        model.capture_count != 2 || model.capture[1] != 'Y') {
        fputs("Expected Y written while X was still shifting.\n", stderr);
        return EXIT_FAILURE;
    }
    if ((regs.read_cr1(regs.context) & (UART_CR1_TXEIE | UART_CR1_TCIE)) != 0 ||
        !usart_model_finish_frame(&model) || !usart_model_load_shift_register(&model) ||
        (model.sr & UART_SR_TXE) == 0) {
        fputs("Expected DR empty and interrupt source disarmed after loading Y.\n", stderr);
        return EXIT_FAILURE;
    }

    uart_irq_handler();  /* Late entry after disarm, with DR ready again. */
    if (model.error != USART_MODEL_OK || model.capture_count != sizeof message ||
        memcmp(model.capture, message, sizeof message) != 0 ||
        (regs.read_cr1(regs.context) & (UART_CR1_TXEIE | UART_CR1_TCIE)) != 0) {
        fputs("Late entry must preserve XY and leave TX interrupts disabled.\n", stderr);
        return EXIT_FAILURE;
    }
    printf("DR capture after late entry: %02X %02X\n",
           (unsigned)model.capture[0], (unsigned)model.capture[1]);
    return EXIT_SUCCESS;
}
