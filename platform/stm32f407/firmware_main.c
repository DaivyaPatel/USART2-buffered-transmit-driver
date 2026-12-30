#include "usart2_mmio.h"

void SystemInit(void)
{
}

int main(void)
{
    (void)stm32f407_usart2_init(16000000u, 9600u);
    for (;;) {
    }
}
