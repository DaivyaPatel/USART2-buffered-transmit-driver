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
    const uint8_t message[] = "HELLO";
    const size_t length = sizeof message - 1;
    usart_model_t model;
    uart_registers_t regs = usart_model_init(&model);
    if (!uart_init(regs, 16000000, 9600) || uart_write(message, length) != length ||
        model.capture_count != 0) {
        fputs("Expected five queued bytes before the first interrupt.\n", stderr);
        return EXIT_FAILURE;
    }

    for (size_t i = 0; i < length; ++i) {
        if (!usart_model_dispatch_tx_irq(&model, service_irq, NULL) ||
            model.capture_count != i + 1 || model.capture[i] != message[i]) {
            fprintf(stderr, "Unexpected DR capture at interrupt %zu.\n", i + 1);
            return EXIT_FAILURE;
        }
        bool armed = (regs.read_cr1(regs.context) & UART_CR1_TXEIE) != 0;
        bool txe = (model.sr & UART_SR_TXE) != 0;
        if (armed != (i + 1 < length) || txe) {
            fprintf(stderr, "Unexpected TXE or TXEIE after byte %zu.\n", i + 1);
            return EXIT_FAILURE;
        }
        printf("IRQ %zu: DR=0x%02X (%c), TXE=%d, TXEIE=%d\n",
               i + 1, (unsigned)model.capture[i], model.capture[i], txe, armed);

        if (usart_model_dispatch_tx_irq(&model, service_irq, NULL) ||
            model.capture_count != i + 1) {
            fputs("Busy DR must suppress a second dispatch.\n", stderr);
            return EXIT_FAILURE;
        }
        if (!usart_model_load_shift_register(&model) || !usart_model_finish_frame(&model)) {
            fputs("Could not advance the captured byte through the transmitter.\n", stderr);
            return EXIT_FAILURE;
        }
    }
    if (model.error != USART_MODEL_OK || model.capture_count != length ||
        memcmp(model.capture, message, length) != 0) {
        fputs("Expected exactly HELLO in DR write order.\n", stderr);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
