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
    const uint8_t message[] = { 'A', 'B' };
    usart_model_t model;
    uart_registers_t regs = usart_model_init(&model);
    if (!uart_init(regs, 16000000, 9600) || uart_write(message, 1) != 1 ||
        !usart_model_dispatch_tx_irq(&model, service_irq, NULL)) {
        fputs("Could not service the first byte.\n", stderr);
        return EXIT_FAILURE;
    }
    if (model.capture_count != 1 || model.capture[0] != message[0] ||
        (model.config[UART_CONFIG_CR1] & UART_CR1_TXEIE) || (model.sr & UART_SR_TXE)) {
        fputs("Expected A in busy DR and the empty queue disarmed.\n", stderr);
        return EXIT_FAILURE;
    }

    if (uart_write(message + 1, 1) != 1) {
        fputs("The empty software queue must accept B while DR holds A.\n", stderr);
        return EXIT_FAILURE;
    }
    bool armed = (model.config[UART_CONFIG_CR1] & UART_CR1_TXEIE) != 0;
    printf("After enqueue: TXE=%d TXEIE=%d DR writes=%zu\n",
           (model.sr & UART_SR_TXE) != 0, armed, model.capture_count);
    if (!armed || (model.sr & UART_SR_TXE) ||
        usart_model_dispatch_tx_irq(&model, service_irq, NULL) || model.capture_count != 1) {
        fputs("Rearming with busy DR must defer the next write.\n", stderr);
        return EXIT_FAILURE;
    }

    if (!usart_model_load_shift_register(&model)) {
        fputs("Could not move A from DR into the shifter.\n", stderr);
        return EXIT_FAILURE;
    }
    bool txe = (model.sr & UART_SR_TXE) != 0;
    bool tc = (model.sr & UART_SR_TC) != 0;
    printf("Before restart dispatch: TXE=%d TC=%d\n", txe, tc);
    if (!txe || tc || !usart_model_dispatch_tx_irq(&model, service_irq, NULL) ||
        model.error != USART_MODEL_OK || model.capture_count != sizeof message ||
        memcmp(model.capture, message, sizeof message) != 0 ||
        (model.config[UART_CONFIG_CR1] & UART_CR1_TXEIE)) {
        fputs("Expected one restarted write of B and immediate disarm.\n", stderr);
        return EXIT_FAILURE;
    }
    printf("Final DR capture: %02X %02X\n", (unsigned)model.capture[0], (unsigned)model.capture[1]);
    return EXIT_SUCCESS;
}
