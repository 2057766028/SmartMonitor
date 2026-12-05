/**
  ******************************************************************************
  * @file    sys.c
  * @brief   时钟与 NVIC 分组初始化（SPL）
  ******************************************************************************
  */

#include "sys.h"

/**
  * @brief  系统时钟配置：HSE 8MHz -> PLL -> SYSCLK 168MHz
  *         AHB=168MHz, APB1=42MHz(TIMx=84MHz), APB2=84MHz(TIMx=168MHz)
  * @note   PLL: M=8, N=336, P=2 -> 8/8*336/2 = 168MHz；Q=7 -> 48MHz(USB/SDIO)
  */
void Sys_Clock_Init(void)
{
    /* 1. 复位 RCC 到默认 HSI 状态 */
    RCC_DeInit();

    /* 2. 打开 HSE 并等待就绪 */
    RCC_HSEConfig(RCC_HSE_ON);
    if (RCC_WaitForHSEStartUp() != SUCCESS)
    {
        /* HSE 起振失败：退化为 HSI 16MHz 运行，串口会打印错误，便于定位 */
        RCC_HSICmd(ENABLE);
        while (RCC_GetFlagStatus(RCC_FLAG_HSIRDY) == RESET);
        RCC_SYSCLKConfig(RCC_SYSCLKSource_HSI);
        SystemCoreClockUpdate();
        return;
    }

    /* 3. 提高 Flash 等待周期（必须在升频前完成），并开启 ART 加速 */
    FLASH_SetLatency(FLASH_Latency_5);
    FLASH_PrefetchBufferCmd(ENABLE);
    FLASH_InstructionCacheCmd(ENABLE);
    FLASH_DataCacheCmd(ENABLE);

    /* 4. 总线分频 */
    RCC_HCLKConfig(RCC_SYSCLK_Div1);    /* AHB  = 168MHz */
    RCC_PCLK1Config(RCC_HCLK_Div4);     /* APB1 = 42MHz  */
    RCC_PCLK2Config(RCC_HCLK_Div2);     /* APB2 = 84MHz  */

    /* 5. PLL 配置并使能 */
    RCC_PLLConfig(RCC_PLLSource_HSE, 8, 336, 2, 7);
    RCC_PLLCmd(ENABLE);
    while (RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET);

    /* 6. 切换系统时钟到 PLL 并确认 */
    RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
    while (RCC_GetSYSCLKSource() != 0x08);

    SystemCoreClockUpdate();
}

/**
  * @brief  NVIC 优先级分组
  * @note   FreeRTOS 要求全部 4 位都用作抢占优先级（Group 4），
  *         且所有调用 FreeRTOS API 的中断优先级数值必须 >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY
  */
void Sys_NVIC_Init(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
}
