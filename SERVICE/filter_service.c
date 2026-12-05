/**
  ******************************************************************************
  * @file    filter_service.c
  * @brief   数字滤波实现
  * @note    滑动平均窗口 FILTER_WINDOW=8，sum 用 uint32 累加，不会溢出。
  ******************************************************************************
  */

#include <stddef.h>
#include "filter_service.h"

void Filter_MovAvgInit(Filter_MovAvg_t *f, uint16_t init_value)
{
    uint8_t i;

    if (f == NULL) { return; }

    f->sum = 0;
    for (i = 0; i < FILTER_WINDOW; i++)
    {
        f->buf[i] = init_value;
        f->sum += init_value;
    }
    f->index = 0;
    f->count = FILTER_WINDOW;
}

/**
  * @brief  压入新样本，返回最新窗口平均值
  */
uint16_t Filter_MovAvgUpdate(Filter_MovAvg_t *f, uint16_t value)
{
    if (f == NULL) { return value; }

    f->sum -= f->buf[f->index];
    f->buf[f->index] = value;
    f->sum += value;

    f->index = (uint8_t)((f->index + 1U) % FILTER_WINDOW);
    if (f->count < FILTER_WINDOW) { f->count++; }

    return (uint16_t)(f->sum / f->count);
}

uint16_t Filter_MovAvgGet(const Filter_MovAvg_t *f)
{
    if (f == NULL || f->count == 0U) { return 0; }
    return (uint16_t)(f->sum / f->count);
}

/**
  * @brief  三点中值滤波（去掉单点脉冲干扰）
  */
uint16_t Filter_Median3(uint16_t a, uint16_t b, uint16_t c)
{
    if ((a >= b && a <= c) || (a <= b && a >= c)) { return a; }
    if ((b >= a && b <= c) || (b <= a && b >= c)) { return b; }
    return c;
}

/**
  * @brief  去极值平均：去掉一个最大和一个最小后求平均
  */
uint16_t Filter_TrimMean(const uint16_t *buf, uint8_t n)
{
    uint32_t sum = 0;
    uint16_t max, min;
    uint8_t  i;
    uint8_t  max_cnt = 1, min_cnt = 1;

    if (buf == NULL || n == 0U) { return 0; }
    if (n < 3U)
    {
        for (i = 0; i < n; i++) { sum += buf[i]; }
        return (uint16_t)(sum / n);
    }

    max = min = buf[0];
    for (i = 1; i < n; i++)
    {
        if (buf[i] > max) { max = buf[i]; }
        if (buf[i] < min) { min = buf[i]; }
    }

    for (i = 0; i < n; i++)
    {
        if (buf[i] == max && max_cnt) { max_cnt = 0; continue; }
        if (buf[i] == min && min_cnt) { min_cnt = 0; continue; }
        sum += buf[i];
    }

    return (uint16_t)(sum / (n - 2U));
}
