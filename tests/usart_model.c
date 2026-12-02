#include "usart_model.h"

static uint32_t read_sr(void *context)
{
    usart_model_t *model = context;
    model->sr_read = true;
    return model->sr;
}

static uint32_t read_cr1(void *context)
{
    usart_model_t *model = context;
    return model->config[UART_CONFIG_CR1];
}

static void write_config(void *context, uart_config_register_t reg, uint32_t value)
{
    usart_model_t *model = context;
    model->config[reg] = value;
}

static void write_dr(void *context, uint8_t byte)
{
    usart_model_t *model = context;
    if (model->error != USART_MODEL_OK) {
        return;
    }
    if ((model->sr & UART_SR_TXE) == 0) {
        model->error = USART_MODEL_DR_BUSY;
        return;
    }
    if (model->capture_count == USART_CAPTURE_CAPACITY) {
        model->error = USART_MODEL_CAPTURE_FULL;
        return;
    }

    model->capture[model->capture_count++] = byte;
    model->sr &= ~UART_SR_TXE;
    if (model->sr_read) {
        model->sr &= ~UART_SR_TC;
    }
    model->sr_read = false;
}

static uart_irq_state_t save_and_mask_irq(void *context)
{
    usart_model_t *model = context;
    uart_irq_state_t saved = model->irq_masked;
    model->irq_masked = true;
    return saved;
}

static void restore_irq(void *context, uart_irq_state_t saved)
{
    usart_model_t *model = context;
    model->irq_masked = saved != 0;
}

uart_registers_t usart_model_init(usart_model_t *model)
{
    *model = (usart_model_t){ .sr = UART_SR_TXE | UART_SR_TC };
    return (uart_registers_t){
        .context = model,
        .read_sr = read_sr,
        .read_cr1 = read_cr1,
        .write_config = write_config,
        .write_dr = write_dr,
        .save_and_mask_irq = save_and_mask_irq,
        .restore_irq = restore_irq
    };
}

bool usart_model_load_shift_register(usart_model_t *model)
{
    if (model->shift_register_busy || (model->sr & UART_SR_TXE) != 0) {
        return false;
    }
    model->shift_register_busy = true;
    model->sr |= UART_SR_TXE;
    return true;
}

bool usart_model_finish_frame(usart_model_t *model)
{
    if (!model->shift_register_busy) {
        return false;
    }
    model->shift_register_busy = false;
    if ((model->sr & UART_SR_TXE) != 0) {
        model->sr |= UART_SR_TC;
    }
    return true;
}

bool usart_model_dispatch_tx_irq(const usart_model_t *model,
                                 void (*handler)(void *), void *context)
{
    if (model->irq_masked || (model->sr & UART_SR_TXE) == 0 ||
        (model->config[UART_CONFIG_CR1] & UART_CR1_TXEIE) == 0) {
        return false;
    }
    handler(context);
    return true;
}
