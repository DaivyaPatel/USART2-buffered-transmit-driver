#include "usart_model.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

static void count_irq(void *context)
{
    unsigned *calls = context;
    ++*calls;
}

static bool expect_dispatch(usart_model_t *model, unsigned *calls, bool expected)
{
    unsigned before = *calls;
    bool delivered = usart_model_dispatch_tx_irq(model, count_irq, calls);
    if (delivered == expected && *calls - before == (unsigned)expected &&
        !model->sr_read) {
        return true;
    }
    fprintf(stderr, "Expected delivery=%d, got %d (%u calls), SR=%#" PRIx32
            ", CR1=%#" PRIx32 ", masked=%d, SR-read latch=%d\n",
            expected, delivered, *calls - before, model->sr,
            model->config[UART_CONFIG_CR1], model->irq_masked, model->sr_read);
    return false;
}

int main(void)
{
    static const struct {
        bool txe, txeie, masked, expected;
    } cases[] = {
        {false, false, false, false}, {false, false, true, false},
        {false, true,  false, false}, {false, true,  true, false},
        {true,  false, false, false}, {true,  false, true, false},
        {true,  true,  false, true }, {true,  true,  true, false}
    };
    usart_model_t model;
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        uart_registers_t regs = usart_model_init(&model);
        unsigned calls = 0;
        if (!cases[i].txe) {
            regs.write_dr(regs.context, 'A');
        }
        regs.write_config(regs.context, UART_CONFIG_CR1,
                          cases[i].txeie ? UART_CR1_TXEIE : 0);
        if (cases[i].masked) {
            regs.save_and_mask_irq(regs.context);
        }
        if (!expect_dispatch(&model, &calls, cases[i].expected)) {
            return EXIT_FAILURE;
        }
    }

    uart_registers_t regs = usart_model_init(&model);
    unsigned calls = 0;
    uart_irq_state_t saved = regs.save_and_mask_irq(regs.context);
    regs.write_config(regs.context, UART_CONFIG_CR1, UART_CR1_TXEIE);
    regs.read_sr(regs.context);
    regs.write_dr(regs.context, 'B');
    if (!usart_model_load_shift_register(&model) || model.sr != UART_SR_TXE) {
        fputs("Expected TXE high and TC low while B is shifting.\n", stderr);
        return EXIT_FAILURE;
    }
    if (!expect_dispatch(&model, &calls, false)) {
        return EXIT_FAILURE;
    }
    regs.restore_irq(regs.context, saved);
    /* The counting handler leaves the source asserted across both steps. */
    for (unsigned step = 0; step < 2; ++step) {
        if (!expect_dispatch(&model, &calls, true)) {
            return EXIT_FAILURE;
        }
    }
    return EXIT_SUCCESS;
}
