#include "stm32f10x.h"

void SysTick_Init(void)
{
    SysTick_Config(SystemCoreClock / 100);
    NVIC_SetPriority(SysTick_IRQn, 0);
}
