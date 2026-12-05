/**
  ******************************************************************************
  * @file    sensor_service.h
  * @brief   传感器采样服务：统一采集、滤波、单位换算、有效性标记
  ******************************************************************************
  */

#ifndef __SENSOR_SERVICE_H
#define __SENSOR_SERVICE_H

#include "stm32f4xx.h"
#include "board_config.h"
#define TEMP_INVALID (-999.0f)
#define HUMIDITY_INVALID (-1.0f)
#define ANALOG_ENABLE_SMOKE (1U << 0)
#define ANALOG_ENABLE_LIGHT (1U << 1)

/* 传感器故障位（对应 SensorData_t.error） */
#define SENSOR_ERR_MQ2          (1U << 0)
#define SENSOR_ERR_TEMP         (1U << 1)
#define SENSOR_ERR_LIGHT        (1U << 2)

static inline uint8_t Sensor_SmokePercent(uint16_t adc)
{
    if (adc >= MQ2_ADC_AT_100_PCT) { return 100U; }
    return (uint8_t)(((uint32_t)adc * 100U + MQ2_ADC_AT_100_PCT / 2U) / MQ2_ADC_AT_100_PCT);
}

typedef struct
{
    uint16_t mq2_adc;           /* 烟雾 ADC 0~4095（滑动平均后）   */
    float    temperature;       /* ℃，无效为 TEMP_INVALID          */
    float    humidity;          /* %RH，与温度来自同一次采样 */
    uint16_t light_adc;         /* 光照 ADC                        */
    uint8_t  light_pct;         /* 光照百分比 0~100                */
    uint8_t  analog_valid;      /* ANALOG_ENABLE_*，仅有效采样后置位 */
    uint16_t error;             /* SENSOR_ERR_x 组合               */
} SensorData_t;

void        SensorService_Init(void);
void        SensorService_Update(SensorData_t *out);

#endif /* __SENSOR_SERVICE_H */
