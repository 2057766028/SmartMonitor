/**
  ******************************************************************************
  * @file    app_control.h
  * @brief   执行器联动（自动/手动模式、电机、照明、声光）
  ******************************************************************************
  */

#ifndef __APP_CONTROL_H
#define __APP_CONTROL_H

#include "stm32f4xx.h"
#include "sensor_service.h"

void AppControl_Init(void);
void AppControl_Apply(const SensorData_t *data, uint32_t events);

#endif /* __APP_CONTROL_H */
