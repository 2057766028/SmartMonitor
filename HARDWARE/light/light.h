/**
  ******************************************************************************
  * @file    light.h
  * @brief   光敏电阻接口
  ******************************************************************************
  */

#ifndef __LIGHT_H
#define __LIGHT_H

#include "stm32f4xx.h"
#include "board_config.h"

uint8_t Light_PercentFromADC(uint16_t raw);


#endif /* __LIGHT_H */
