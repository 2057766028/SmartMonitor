/**
  ******************************************************************************
  * @file    adc.h
  * @brief   ADC1 底层采样接口
  ******************************************************************************
  */

#ifndef __ADC_H
#define __ADC_H

#include "stm32f4xx.h"
#include "board_config.h"

uint8_t ADCx_ReadAverageChecked(uint8_t channel, uint8_t n, uint16_t *raw);

void     ADCx_Init(void);
uint16_t ADCx_ReadChannel(uint8_t channel);
uint8_t  ADCx_ReadChannelChecked(uint8_t channel, uint16_t *raw);
uint16_t ADCx_ReadAverage(uint8_t channel, uint8_t n);
uint16_t ADCx_ToMillivolt(uint16_t raw);

#endif /* __ADC_H */
