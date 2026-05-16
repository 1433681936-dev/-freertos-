#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"

/* 这个工程不再用 SysTick 做微秒延时，因为 SysTick 已经被 FreeRTOS
   用作系统节拍源。
   这里改用 DWT_CYCCNT，它是一个持续递增的 CPU 周期计数器，
   更适合在 RTOS 运行时做短时间忙等待。 */
#define DEMCR_REG               (*((volatile uint32_t *)0xE000EDFC))
#define DWT_CTRL_REG            (*((volatile uint32_t *)0xE0001000))
#define DWT_CYCCNT_REG          (*((volatile uint32_t *)0xE0001004))
#define DEMCR_TRCENA_BIT        (1UL << 24)
#define DWT_CYCCNTENA_BIT       (1UL << 0)

static uint8_t dwtInited = 0;

static void Delay_DWT_Init(void)
{
    if (dwtInited)
    {
        return;
    }

    DEMCR_REG |= DEMCR_TRCENA_BIT;
    DWT_CYCCNT_REG = 0;
    DWT_CTRL_REG |= DWT_CYCCNTENA_BIT;

    dwtInited = 1;
}

void Delay_us(uint32_t xus)
{
    uint32_t start;
    uint32_t ticks;

    /* 先确保 DWT 周期计数器已经打开，
       再把“微秒”换算成当前主频下对应的 CPU 周期数。 */
    Delay_DWT_Init();

    start = DWT_CYCCNT_REG;
    ticks = xus * (SystemCoreClock / 1000000U);

    while ((DWT_CYCCNT_REG - start) < ticks)
    {
    }
}

void Delay_ms(uint32_t ms)
{
    /* 调度器启动前，保持原来的忙等待行为；
       调度器启动后，改成让出 CPU，交给 FreeRTOS 调度其他任务。 */
    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
    {
        vTaskDelay(pdMS_TO_TICKS(ms));
    }
    else
    {
        while (ms--)
        {
            Delay_us(1000);
        }
    }
}

void Delay_s(uint32_t xs)
{
    while (xs--)
    {
        Delay_ms(1000);
    }
}
