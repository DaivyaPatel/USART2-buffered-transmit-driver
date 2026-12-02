#ifndef USART_MODEL_H
#define USART_MODEL_H

#include "uart_registers.h"

#include <stdbool.h>
#include <stddef.h>

enum { USART_CAPTURE_CAPACITY = 32 };

typedef enum {
    USART_MODEL_OK,
    USART_MODEL_DR_BUSY,
    USART_MODEL_CAPTURE_FULL
} usart_model_error_t;

typedef struct {
    uint32_t sr;
    uint32_t config[UART_CONFIG_COUNT];
    uint8_t capture[USART_CAPTURE_CAPACITY];
    size_t capture_count;
    bool sr_read;
    /* Tests check this after driving the fixture. First error lasts until reset. */
    usart_model_error_t error;
} usart_model_t;

/* Reset the fixture and bind its register operations. IRQ callbacks are null. */
uart_registers_t usart_model_init(usart_model_t *model);

#endif
