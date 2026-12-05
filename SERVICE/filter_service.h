/**
  ******************************************************************************
  * @file    filter_service.h
  * @brief   数字滤波服务：滑动平均、中值、去极值平均
  ******************************************************************************
  */

#ifndef __FILTER_SERVICE_H
#define __FILTER_SERVICE_H

#include "stm32f4xx.h"

#define FILTER_WINDOW       8U

typedef struct
{
    uint16_t buf[FILTER_WINDOW];
    uint32_t sum;
    uint8_t  index;
    uint8_t  count;
} Filter_MovAvg_t;

void     Filter_MovAvgInit(Filter_MovAvg_t *f, uint16_t init_value);
uint16_t Filter_MovAvgUpdate(Filter_MovAvg_t *f, uint16_t value);
uint16_t Filter_MovAvgGet(const Filter_MovAvg_t *f);

uint16_t Filter_Median3(uint16_t a, uint16_t b, uint16_t c);
uint16_t Filter_TrimMean(const uint16_t *buf, uint8_t n);

#endif /* __FILTER_SERVICE_H */
