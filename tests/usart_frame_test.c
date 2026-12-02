#include "usart_model.h"

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    usart_model_t model;
    uart_registers_t regs = usart_model_init(&model);
    if (usart_model_load_shift_register(&model) || usart_model_finish_frame(&model)) {
        fputs("Idle transmitter accepted a transfer event.\n", stderr);
        return EXIT_FAILURE;
    }

    regs.read_sr(regs.context);
    regs.write_dr(regs.context, 'H');
    if (model.sr != 0 || !usart_model_load_shift_register(&model) ||
        model.sr != UART_SR_TXE || model.capture_count != 1) {
        fputs("Loading H must free DR while the frame is active.\n", stderr);
        return EXIT_FAILURE;
    }

    if (!usart_model_finish_frame(&model) || model.sr != (UART_SR_TXE | UART_SR_TC) ||
        model.capture_count != 1 || model.capture[0] != 'H') {
        fputs("Finishing a single frame must raise TC and preserve H.\n", stderr);
        return EXIT_FAILURE;
    }

    /* Start another burst, this time refilling DR while H is shifting. */
    regs = usart_model_init(&model);
    regs.read_sr(regs.context);
    regs.write_dr(regs.context, 'H');
    if (!usart_model_load_shift_register(&model)) {
        fputs("H must enter the idle shift register.\n", stderr);
        return EXIT_FAILURE;
    }
    regs.read_sr(regs.context);
    regs.write_dr(regs.context, 'E');
    if (usart_model_load_shift_register(&model) || !usart_model_finish_frame(&model) ||
        model.sr != 0 || model.capture_count != 2) {
        fputs("Finishing H with E pending must leave TXE and TC clear.\n", stderr);
        return EXIT_FAILURE;
    }

    if (!usart_model_load_shift_register(&model) || model.sr != UART_SR_TXE ||
        !usart_model_finish_frame(&model) || model.sr != (UART_SR_TXE | UART_SR_TC)) {
        fputs("Only completion of E with DR empty may raise TC.\n", stderr);
        return EXIT_FAILURE;
    }
    if (model.error != USART_MODEL_OK || model.capture_count != 2 ||
        model.capture[0] != 'H' || model.capture[1] != 'E') {
        fputs("Frame events must preserve the original DR write capture.\n", stderr);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
