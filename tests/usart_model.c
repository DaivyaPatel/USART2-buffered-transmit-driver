#include "usart_model.h"

static uint32_t read_sr(void *context)
{
    usart_model_t *model = context;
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

uart_registers_t usart_model_init(usart_model_t *model)
{
    *model = (usart_model_t){ .sr = UART_SR_TXE | UART_SR_TC };
    return (uart_registers_t){
        .context = model,
        .read_sr = read_sr,
        .read_cr1 = read_cr1,
        .write_config = write_config
    };
}
