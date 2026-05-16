/**
  ******************************************************************************
  * @file    Project/STM32F10x_StdPeriph_Template/stm32f10x_it.c
  * @author  MCD Application Team
  * @version V3.5.0
  * @date    08-April-2011
  * @brief   Main Interrupt Service Routines.
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "stm32f10x_it.h"

/******************************************************************************/
/*            Cortex-M3 Processor Exceptions Handlers                         */
/******************************************************************************/

void NMI_Handler(void)
{
}

void HardFault_Handler(void)
{
    while (1)
    {
    }
}

void MemManage_Handler(void)
{
    while (1)
    {
    }
}

void BusFault_Handler(void)
{
    while (1)
    {
    }
}

void UsageFault_Handler(void)
{
    while (1)
    {
    }
}

/* SVC_Handler is intentionally not defined here.
   FreeRTOSConfig.h remaps the FreeRTOS port's vPortSVCHandler() to the
   exception name SVC_Handler, so the RTOS owns this vector directly. */

void DebugMon_Handler(void)
{
}

/* PendSV_Handler is also owned by the FreeRTOS port because context switching
   on Cortex-M is performed from the PendSV exception. */

/* SysTick_Handler is not implemented here.
   FreeRTOS uses SysTick as the kernel tick interrupt, so the handler comes
   from the FreeRTOS port rather than the old bare-metal controlFlag logic. */

/******************************************************************************/
/*                 STM32F10x Peripherals Interrupt Handlers                   */
/******************************************************************************/

/* Add peripheral IRQ handlers here when they are needed. */
