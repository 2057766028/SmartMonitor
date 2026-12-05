/**
  ******************************************************************************
  * @file    usart.c
  * @brief   调试串口 USART1（PA9/PA10，115200-8-N-1）+ printf 重定向 + 线程安全日志
  ******************************************************************************
  */

#include "usart.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

static SemaphoreHandle_t s_log_mutex = NULL;
static char              s_log_buf[USART_LOG_BUF_SIZE];

/* Keil AC5/AC6 下屏蔽半主机模式，避免未接调试器时卡死 */
#if defined(__CC_ARM)
#pragma import(__use_no_semihosting)
struct __FILE { int handle; };
FILE __stdout;
void _sys_exit(int x) { (void)x; }
void _ttywrch(int ch) { (void)ch; }
#endif

/**
  * @brief  USART1 初始化
  */
void USART_DebugInit(uint32_t baudrate)
{
    GPIO_InitTypeDef  GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;

    RCC_AHB1PeriphClockCmd(DEBUG_USART_GPIO_CLK, ENABLE);
    RCC_APB2PeriphClockCmd(DEBUG_USART_CLK, ENABLE);

    /* PA9  TX 复用推挽 */
    GPIO_InitStructure.GPIO_Pin   = DEBUG_USART_TX_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
    GPIO_Init(DEBUG_USART_GPIO_PORT, &GPIO_InitStructure);

    /* PA10 RX 复用（上拉，防止悬空误触发） */
    GPIO_InitStructure.GPIO_Pin  = DEBUG_USART_RX_PIN;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(DEBUG_USART_GPIO_PORT, &GPIO_InitStructure);

    GPIO_PinAFConfig(DEBUG_USART_GPIO_PORT, DEBUG_USART_TX_PINSOURCE, DEBUG_USART_AF);
    GPIO_PinAFConfig(DEBUG_USART_GPIO_PORT, DEBUG_USART_RX_PINSOURCE, DEBUG_USART_AF);

    USART_InitStructure.USART_BaudRate            = baudrate;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(DEBUG_USART, &USART_InitStructure);

    USART_Cmd(DEBUG_USART, ENABLE);

    s_log_mutex = xSemaphoreCreateMutex();
}

/**
  * @brief  发送单个字节（阻塞到发送完成）
  */
void USART_SendByte(uint8_t ch)
{
    while (USART_GetFlagStatus(DEBUG_USART, USART_FLAG_TXE) == RESET);
    USART_SendData(DEBUG_USART, ch);
}

/**
  * @brief  发送字符串
  */
void USART_SendString(const char *str)
{
    if (str == NULL) { return; }
    while (*str != '\0')
    {
        USART_SendByte((uint8_t)*str++);
    }
    while (USART_GetFlagStatus(DEBUG_USART, USART_FLAG_TC) == RESET);
}

/**
  * @brief  线程安全格式化输出（多任务同时打印不会交织）
  */
void USART_Printf(const char *fmt, ...)
{
    va_list ap;
    uint8_t locked = 0;

    if (s_log_mutex != NULL && xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
    {
        locked = (xSemaphoreTake(s_log_mutex, pdMS_TO_TICKS(100)) == pdTRUE) ? 1U : 0U;
    }

    va_start(ap, fmt);
    (void)vsnprintf(s_log_buf, sizeof(s_log_buf), fmt, ap);
    va_end(ap);

    USART_SendString(s_log_buf);

    if (locked) { xSemaphoreGive(s_log_mutex); }
}

/**
  * @brief  printf 重定向（供 printf / sprintf 到串口使用）
  */
int fputc(int ch, FILE *f)
{
    (void)f;
    USART_SendByte((uint8_t)ch);
    return ch;
}
