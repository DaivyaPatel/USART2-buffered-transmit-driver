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
    bool shift_register_busy;
    bool irq_masked;
    /* Tests check this after driving the fixture. First error lasts until reset. */
    usart_model_error_t error;
} usart_model_t;

/* Reset the fixture with interrupts unmasked and bind its operations. */
uart_registers_t usart_model_init(usart_model_t *model);

/* Each event advances one stage and returns false if it cannot occur.
 * After a frame finishes, a pending DR byte needs a separate transfer event.
 */
bool usart_model_load_shift_register(usart_model_t *model);
bool usart_model_finish_frame(usart_model_t *model);

/* Sample the TX interrupt level once. Return true if handler(context) ran. */
bool usart_model_dispatch_tx_irq(const usart_model_t *model,
                                 void (*handler)(void *), void *context);

#endif
