/**
  ******************************************************************************
  * @file    PWM.c
  * @brief   电机PWM输出模块(TIM2)
  * @note    PA1 -> TIM2_CH2 (右轮PWM)
  *          PA2 -> TIM2_CH3 (左轮PWM)
  *          PWM频率: 10kHz (PSC=72-1, ARR=100-1)
  *          PWM分辨率: 1%(0~100对应占空比0%~100%)
  ******************************************************************************
  */

#include "stm32f10x.h"

/**
  * @brief  PWM初始化(TIM2 CH2/CH3)
  * @note   时钟计算: APB1定时器时钟72MHz
  *          频率: 72MHz / 72 / 100 = 10kHz
  *          ARR=100 使得PWM分辨率1%(计数0~100)
  */
void PWM_Init(void)
{
	/* 使能时钟: TIM2 + GPIOA */
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	
	/* GPIO配置为复用推挽输出 */
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_2;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	TIM_InternalClockConfig(TIM2);
	
	/* 定时器基配置 */
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStructure.TIM_Period = 100 - 1;		/* ARR=100, PWM分辨率1% */
	TIM_TimeBaseInitStructure.TIM_Prescaler = 72 - 1;	/* PSC=71, 72MHz->1MHz */
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;
	TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);
	
	/* PWM通道配置 */
	TIM_OCInitTypeDef TIM_OCInitStructure;
	TIM_OCStructInit(&TIM_OCInitStructure);
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;         /* PWM模式1 */
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High; /* 高电平有效 */
	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
	TIM_OCInitStructure.TIM_Pulse = 0;                        /* 初始占空比0% */

	/* Channel 2 -> PA1 (右轮PWM) */
	TIM_OC2Init(TIM2, &TIM_OCInitStructure);
	TIM_OC2PreloadConfig(TIM2, TIM_OCPreload_Enable);        /* 使能预装载寄存器 */

	/* Channel 3 -> PA2 (左轮PWM) */
	TIM_OC3Init(TIM2, &TIM_OCInitStructure);
	TIM_OC3PreloadConfig(TIM2, TIM_OCPreload_Enable);

	TIM_ARRPreloadConfig(TIM2, ENABLE);                      /* 使能ARR预装载 */
	TIM_Cmd(TIM2, ENABLE);
}

/**
  * @brief  设置左轮PWM(占空比0~100)
  * @param  Compare: 比较值(对应占空比百分比)
  * @note   TIM2_CH3 -> PA2
  */
void PWM_SetCompare3(uint16_t Compare)
{
	TIM_SetCompare3(TIM2, Compare);
}

/**
  * @brief  设置右轮PWM(占空比0~100)
  * @param  Compare: 比较值(对应占空比百分比)
  * @note   TIM2_CH2 -> PA1
  */
void PWM_SetCompare2(uint16_t Compare)
{
	TIM_SetCompare2(TIM2, Compare);
}
