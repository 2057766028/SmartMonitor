/**
  ******************************************************************************
  * @file    delay.h
  * @brief   延时接口
  ******************************************************************************
  */

#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f4xx.h"

void Delay_Init(void);
void delay_us(uint32_t us);
void delay_ms(uint32_t ms);
void delay_ms_block(uint32_t ms);

#endif /* __DELAY_H */
