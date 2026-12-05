/**
  ******************************************************************************
  * @file    usart.h
  * @brief   调试串口接口
  ******************************************************************************
  */

#ifndef __USART_H
#define __USART_H

#include "stm32f4xx.h"
#include "board_config.h"

#define USART_LOG_BUF_SIZE      192U

void USART_DebugInit(uint32_t baudrate);
void USART_SendByte(uint8_t ch);
void USART_SendString(const char *str);
void USART_Printf(const char *fmt, ...);

/* 统一日志宏，方便后期一键关闭 */
#define LOG(fmt, ...)           USART_Printf("[%8lu] " fmt "\r\n", (unsigned long)xTaskGetTickCount(), ##__VA_ARGS__)
#define LOG_RAW(fmt, ...)       USART_Printf(fmt, ##__VA_ARGS__)

#endif /* __USART_H */
