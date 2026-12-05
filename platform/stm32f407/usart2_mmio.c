#include "usart2_mmio.h"
#include "stm32f4xx.h"
#include "uart.h"

_Static_assert(UART_SR_TC == USART_SR_TC, "TC mask mismatch");
_Static_assert(UART_SR_TXE == USART_SR_TXE, "TXE mask mismatch");
_Static_assert(UART_CR1_TE == USART_CR1_TE, "TE mask mismatch");
_Static_assert(UART_CR1_TCIE == USART_CR1_TCIE, "TCIE mask mismatch");
_Static_assert(UART_CR1_TXEIE == USART_CR1_TXEIE, "TXEIE mask mismatch");
_Static_assert(UART_CR1_UE == USART_CR1_UE, "UE mask mismatch");

static uint32_t read_sr(void *context)
{
    USART_TypeDef *usart = context;
    return usart->SR;
}

static uint32_t read_cr1(void *context)
{
    USART_TypeDef *usart = context;
    return usart->CR1;
}

static void write_config(void *context, uart_config_register_t reg, uint32_t value)
{
    USART_TypeDef *usart = context;
    switch (reg) {
    case UART_CONFIG_BRR: usart->BRR = value; break;
    case UART_CONFIG_CR1: usart->CR1 = value; break;
    case UART_CONFIG_CR2: usart->CR2 = value; break;
    case UART_CONFIG_CR3: usart->CR3 = value; break;
    case UART_CONFIG_COUNT: break;
    }
}

static void write_dr(void *context, uint8_t byte)
{
    USART_TypeDef *usart = context;
    usart->DR = byte;
}

static uart_irq_state_t save_and_mask_irq(void *context)
{
    (void)context;
    uart_irq_state_t saved = __get_PRIMASK();
    __disable_irq();
    return saved;
}

static void restore_irq(void *context, uart_irq_state_t saved)
{
    (void)context;
    __set_PRIMASK(saved);
}

void stm32f407_bind_usart2_mmio(uart_registers_t *regs)
{
    regs->context = USART2;
    regs->read_sr = read_sr;
    regs->read_cr1 = read_cr1;
    regs->write_config = write_config;
    regs->write_dr = write_dr;
    regs->save_and_mask_irq = save_and_mask_irq;
    regs->restore_irq = restore_irq;
}

bool stm32f407_usart2_init(uint32_t pclk1_hz, uint32_t baud)
{
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
    /* Read back the clock enable before accessing USART2 registers. */
    (void)RCC->APB1ENR;

    uart_registers_t regs;
    stm32f407_bind_usart2_mmio(&regs);
    if (!uart_init(regs, pclk1_hz, baud)) {
        return false;
    }

    NVIC_EnableIRQ(USART2_IRQn);
    return true;
}

void USART2_IRQHandler(void)
{
    uart_irq_handler();
}
