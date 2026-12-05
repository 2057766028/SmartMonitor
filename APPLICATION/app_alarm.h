/**
  ******************************************************************************
  * @file    app_alarm.h
  * @brief   报警管理（声光节奏 / 等级 / 锁存确认）
  ******************************************************************************
  */

#ifndef __APP_ALARM_H
#define __APP_ALARM_H

#include "stm32f4xx.h"

void    AppAlarm_Init(void);
void    AppAlarm_Update(uint32_t events);
void    AppAlarm_Tick(uint16_t elapsed_ms);
uint8_t AppAlarm_BuzzerOn(void);
uint8_t AppAlarm_LedOn(void);

#endif /* __APP_ALARM_H */
