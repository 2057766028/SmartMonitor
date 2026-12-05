/**
  ******************************************************************************
  * @file    fsmc.h
  * @brief   FSMC 接口（本工程只驱动板载 TFT LCD，不初始化外扩 SRAM）
  ******************************************************************************
  */

#ifndef __FSMC_H
#define __FSMC_H

#include "stm32f4xx.h"
#include "board_config.h"

void FSMC_Init(void);

#endif /* __FSMC_H */
