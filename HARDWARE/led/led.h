/**
  ******************************************************************************
  * @file    led.h
  * @brief   板载 LED 接口
  ******************************************************************************
  */

#ifndef __LED_H
#define __LED_H

#include "stm32f4xx.h"
#include "board_config.h"

#define LED_NUM     3U
#define LED_RUN     0U      /* PE3 */
#define LED_ALARM   1U      /* PE4 */
#define LED_LIGHT   2U      /* PG9 */

void LED_Init(void);
void LED_Set(uint8_t idx, uint8_t on);
void LED_All(uint8_t on);
void LED_Toggle(uint8_t idx);

#endif /* __LED_H */
