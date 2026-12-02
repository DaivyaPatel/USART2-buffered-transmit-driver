#include "usart_model.h"

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    usart_model_t model;
    uart_registers_t regs = usart_model_init(&model);
    if (model.irq_masked) {
        fputs("Reset must start with interrupts unmasked.\n", stderr);
        return EXIT_FAILURE;
    }

    uart_irq_state_t outer = regs.save_and_mask_irq(regs.context);
    if (!model.irq_masked) {
        fputs("Entering the outer critical section must mask interrupts.\n", stderr);
        return EXIT_FAILURE;
    }

    uart_irq_state_t inner = regs.save_and_mask_irq(regs.context);
    if (!model.irq_masked) {
        fputs("Nested entry must keep interrupts masked.\n", stderr);
        return EXIT_FAILURE;
    }
    regs.restore_irq(regs.context, inner);
    if (!model.irq_masked) {
        fputs("Inner restore must preserve the outer critical section.\n", stderr);
        return EXIT_FAILURE;
    }
    regs.restore_irq(regs.context, outer);
    if (model.irq_masked) {
        fputs("Outer restore must recover the original unmasked state.\n", stderr);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
