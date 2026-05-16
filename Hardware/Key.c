#include "stm32f10x.h"
#include "Delay.h"

void Key_Init(void)
{
    /*
     * 当前工程使用 3 个按键输入：
     * PB10
     * PB11
     * PB15
     */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    /*
     * 这里使用输入上拉模式。
     * 常见接法是：
     * 1. 不按时读到高电平
     * 2. 按下时被拉到低电平
     */
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_11 | GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
}

uint8_t Key_GetNum(void)
{
    uint8_t KeyNum = 0;

    /*
     * 下面采用的是“轮询 + 消抖”的写法。
     * 流程是：
     * 1. 发现按键按下
     * 2. 延时 20ms 过滤抖动
     * 3. 等待按键松开
     * 4. 再延时 20ms 过滤松开抖动
     */
    if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_10) == 0)
    {
        Delay_ms(20);
        while (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_10) == 0);
        Delay_ms(20);
        KeyNum = 1;
    }

    if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_11) == 0)
    {
        Delay_ms(20);
        while (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_11) == 0);
        Delay_ms(20);
        KeyNum = 2;
    }

    if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_15) == 0)
    {
        Delay_ms(20);
        while (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_15) == 0);
        Delay_ms(20);
        KeyNum = 3;
    }

    return KeyNum;
}
