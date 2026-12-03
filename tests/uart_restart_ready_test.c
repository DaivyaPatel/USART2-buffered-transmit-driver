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

static bool check_order(bool writer_first)
{
    const uint8_t message[] = { 'A', 'B' };
    usart_model_t model;
    uart_registers_t regs = usart_model_init(&model);
    if (!uart_init(regs, 16000000, 9600) || uart_write(message, 1) != 1) {
        return false;
    }
    if (writer_first && uart_write(message + 1, 1) != 1) {
        return false;
    }
    if (!usart_model_dispatch_tx_irq(&model, service_irq, NULL) ||
        model.capture_count != 1 || model.capture[0] != message[0]) {
        return false;
    }
    bool armed_after_a = (regs.read_cr1(regs.context) & UART_CR1_TXEIE) != 0;
    if (armed_after_a != writer_first || !usart_model_load_shift_register(&model) ||
        (model.sr & (UART_SR_TXE | UART_SR_TC)) != UART_SR_TXE) {
        return false;
    }
    if (!writer_first) {
        if (usart_model_dispatch_tx_irq(&model, service_irq, NULL) ||
            uart_write(message + 1, 1) != 1 || model.capture_count != 1) {
            return false;
        }
    }

    /* No hardware event between rearming with TXE high and this dispatch. */
    if (!usart_model_dispatch_tx_irq(&model, service_irq, NULL) ||
        model.capture_count != sizeof message || memcmp(model.capture, message, sizeof message) ||
        model.error != USART_MODEL_OK || (regs.read_cr1(regs.context) & UART_CR1_TXEIE)) {
        return false;
    }
    printf("%s: TXEIE after A=%d, captured=%02X %02X\n",
           writer_first ? "Writer first" : "Handler first", armed_after_a,
           (unsigned)model.capture[0], (unsigned)model.capture[1]);
    return true;
}

int main(void)
{
    if (!check_order(false)) {
        fputs("Restart failed with TXE already high and the queue disarmed.\n", stderr);
        return EXIT_FAILURE;
    }
    if (!check_order(true)) {
        fputs("Queued byte lost service after foreground enqueue preceded the ISR.\n", stderr);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
