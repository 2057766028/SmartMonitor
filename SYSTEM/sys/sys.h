/**
  ******************************************************************************
  * @file    sys.h
  * @brief   时钟与 NVIC 初始化接口
  ******************************************************************************
  */

#ifndef __SYS_H
#define __SYS_H

#include "stm32f4xx.h"

void Sys_Clock_Init(void);
void Sys_NVIC_Init(void);

#endif /* __SYS_H */
