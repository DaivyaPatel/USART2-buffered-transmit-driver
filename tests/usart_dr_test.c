#include "usart_model.h"

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    usart_model_t model;
    uart_registers_t regs = usart_model_init(&model);
    regs.read_sr(regs.context);
    regs.write_dr(regs.context, 0x48);
    if (model.error != USART_MODEL_OK || model.capture_count != 1 ||
        model.capture[0] != 0x48 || model.sr != 0 || model.sr_read) {
        fputs("SR read followed by DR write must capture H and clear TXE and TC.\n", stderr);
        return EXIT_FAILURE;
    }

    regs.write_dr(regs.context, 0x45);
    if (model.error != USART_MODEL_DR_BUSY || model.capture_count != 1 ||
        model.capture[0] != 0x48 || model.sr != 0) {
        fputs("A busy DR write must report an error and preserve the capture.\n", stderr);
        return EXIT_FAILURE;
    }

    regs = usart_model_init(&model);
    for (size_t i = 0; i < USART_CAPTURE_CAPACITY; ++i) {
        regs.write_dr(regs.context, (uint8_t)i);
        if (model.error != USART_MODEL_OK || model.sr != UART_SR_TC) {
            fputs("Without an SR read, a DR write clears TXE and preserves TC.\n", stderr);
            return EXIT_FAILURE;
        }
        if (!usart_model_load_shift_register(&model) || !usart_model_finish_frame(&model)) {
            fputs("Each accepted byte must advance through the transmitter.\n", stderr);
            return EXIT_FAILURE;
        }
    }

    regs.write_dr(regs.context, 0xFF);
    if (model.error != USART_MODEL_CAPTURE_FULL ||
        model.capture_count != USART_CAPTURE_CAPACITY ||
        model.sr != (UART_SR_TXE | UART_SR_TC)) {
        fputs("A full capture must report overflow and reject the byte.\n", stderr);
        return EXIT_FAILURE;
    }
    for (size_t i = 0; i < model.capture_count; ++i) {
        if (model.capture[i] != (uint8_t)i) {
            fputs("Captured bytes must retain their original order.\n", stderr);
            return EXIT_FAILURE;
        }
    }
    return EXIT_SUCCESS;
}
