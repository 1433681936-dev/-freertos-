#include "stm32f10x.h"

void LED_Init()
{
    /*
     * 当前板子把两个 LED 接在 PA0 和 PA1。
     * 所以第一步先打开 GPIOA 时钟。
     */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    /*
     * LED 属于典型数字输出设备，
     * 所以这里配置成推挽输出模式。
     */
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /*
     * 初始化时先输出高电平。
     * 具体高亮还是低亮，要看板子接法；
     * 这里保持和你原工程行为一致。
     */
    GPIO_SetBits(GPIOA, GPIO_Pin_1 | GPIO_Pin_0);
}

void LED1_Turn()
{
    /*
     * 翻转 LED1 状态：
     * 当前为 0 就置 1
     * 当前为 1 就清 0
     */
    if (GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_1) == 0)
    {
        GPIO_SetBits(GPIOA, GPIO_Pin_1);
    }
    else
    {
        GPIO_ResetBits(GPIOA, GPIO_Pin_1);
    }
}

void LED2_Turn()
{
    if (GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_0) == 0)
    {
        GPIO_SetBits(GPIOA, GPIO_Pin_0);
    }
    else
    {
        GPIO_ResetBits(GPIOA, GPIO_Pin_0);
    }
}
