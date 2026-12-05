/**
  ******************************************************************************
  * @file    app_monitor.h
  * @brief   数据快照发布 + TFT 页面渲染
  ******************************************************************************
  */

#ifndef __APP_MONITOR_H
#define __APP_MONITOR_H

#include "stm32f4xx.h"
#include "sensor_service.h"

void    AppMonitor_Init(void);
void    AppMonitor_BootStart(void);
void    AppMonitor_BootLine(const char *line, uint8_t step, uint16_t color);
void    AppMonitor_Publish(const SensorData_t *data, uint32_t events);
uint8_t AppMonitor_GetSnapshot(SensorData_t *data, uint32_t *events);
void    AppMonitor_Render(void);
void    AppMonitor_RequestRedraw(void);

#endif /* __APP_MONITOR_H */
