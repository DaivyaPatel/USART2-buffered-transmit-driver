#include "uart.h"
#include "uart_baud.h"

typedef struct {
    uart_registers_t regs;
    uint8_t tx[8];
    uint8_t head;
    uint8_t tail;
    uint8_t count;
} uart_state_t;

static uart_state_t uart;

bool uart_init(uart_registers_t regs, uint32_t pclk1_hz, uint32_t baud)
{
    uint16_t divider = uart_brr_16x(pclk1_hz, baud);
    if (divider == 0) {
        return false;
    }

    uart = (uart_state_t){ .regs = regs };
    regs.write_config(regs.context, UART_CONFIG_CR2, 0);
    regs.write_config(regs.context, UART_CONFIG_CR3, 0);
    regs.write_config(regs.context, UART_CONFIG_BRR, divider);
    regs.write_config(regs.context, UART_CONFIG_CR1, UART_CR1_UE | UART_CR1_TE);
    return true;
}
