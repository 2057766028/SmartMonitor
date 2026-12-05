/**
  ******************************************************************************
  * @file    stm32f4xx_it.c
  * @brief   中断服务程序
  * @note    SVC/PendSV/SysTick 已通过 FreeRTOSConfig.h 映射到 FreeRTOS 移植层，
  *          本文件不得重复定义。
  ******************************************************************************
  */

#include "stm32f4xx.h"
#include "usart.h"

/*------------------------------------------------------------------------------
 * Cortex-M4 内核异常
 *----------------------------------------------------------------------------*/
void NMI_Handler(void)
{
    for (;;) { }
}

void HardFault_Handler(void)
{
    __disable_irq();
    USART_SendString("\r\n[HARDFAULT] system halted\r\n");
    for (;;) { }
}

void MemManage_Handler(void)
{
    __disable_irq();
    USART_SendString("\r\n[MEMFAULT] system halted\r\n");
    for (;;) { }
}

void BusFault_Handler(void)
{
    __disable_irq();
    USART_SendString("\r\n[BUSFAULT] system halted\r\n");
    for (;;) { }
}

void UsageFault_Handler(void)
{
    __disable_irq();
    USART_SendString("\r\n[USAGEFAULT] system halted\r\n");
    for (;;) { }
}

void DebugMon_Handler(void)
{
}

