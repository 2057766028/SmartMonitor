/**
  ******************************************************************************
  * @file    buzzer.h
  * @brief   板载蜂鸣器接口（PG7，高电平响）
  ******************************************************************************
  */

#ifndef __BUZZER_H
#define __BUZZER_H

#include "stm32f4xx.h"
#include "board_config.h"

void Buzzer_Init(void);
void Buzzer_SetState(uint8_t enable);
void Buzzer_Beep(uint16_t ms);

#endif /* __BUZZER_H */
