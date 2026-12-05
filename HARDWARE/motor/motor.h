/**
  ******************************************************************************
  * @file    motor.h
  * @brief   L298N 电机驱动接口
  ******************************************************************************
  */

#ifndef __MOTOR_H
#define __MOTOR_H

#include "stm32f4xx.h"
#include "board_config.h"

void    Motor_Init(void);
void    Motor_SetSpeed(int16_t speed);
void    Motor_Stop(void);
int16_t Motor_GetSpeed(void);

#endif /* __MOTOR_H */
