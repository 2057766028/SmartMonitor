/**
  ******************************************************************************
  * @file    alarm_service.h
  * @brief   报警判定服务：阈值比较 + 回差 + 事件位输出
  ******************************************************************************
  */

#ifndef __ALARM_SERVICE_H
#define __ALARM_SERVICE_H

#include "stm32f4xx.h"
#include "sensor_service.h"
#include "app_config.h"

/* 事件位（与 FreeRTOS 事件组共用同一套定义） */
#define EVENT_SMOKE         (1UL << 0)
#define EVENT_TEMP          (1UL << 1)
#define EVENT_SENSOR_ERR    (1UL << 4)
#define EVENT_ALL_ALARM     (EVENT_SMOKE | EVENT_TEMP)

typedef struct
{
    uint32_t active_mask;       /* 当前处于报警态的事件            */
    uint32_t latched_mask;      /* 已锁存的报警（需人工确认）      */
} AlarmState_t;

void           AlarmService_Init(void);
uint32_t       AlarmService_Evaluate(const SensorData_t *data);
const AlarmState_t *AlarmService_GetState(void);
void           AlarmService_ClearLatch(void);
const char    *AlarmService_Name(uint32_t mask);

#endif /* __ALARM_SERVICE_H */
