#ifndef USART_MODEL_H
#define USART_MODEL_H

#include "uart_registers.h"

typedef struct {
    uint32_t sr;
    uint32_t config[UART_CONFIG_COUNT];
} usart_model_t;

/* Reset the fixture and bind its register operations. DR and IRQ callbacks
 * are currently null. Only status and configuration access are supported.
 */
uart_registers_t usart_model_init(usart_model_t *model);

#endif
