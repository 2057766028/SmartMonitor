/**
  ******************************************************************************
  * @file    tasks.h
  * @brief   FreeRTOS 任务与任务间通信对象声明
  ******************************************************************************
  */

#ifndef __TASKS_H
#define __TASKS_H

#include "stm32f4xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "event_groups.h"

#define TASK_PRIO_SENSOR        3U
#define TASK_PRIO_ALARM         4U
#define TASK_PRIO_CONTROL       3U
#define TASK_PRIO_KEY           2U
#define TASK_PRIO_DISPLAY       1U

#define STACK_SENSOR            320U
#define STACK_ALARM             256U
#define STACK_CONTROL           256U
#define STACK_KEY               224U
#define STACK_DISPLAY           1024U

#define SENSOR_PERIOD_MS        50U
#define KEY_PERIOD_MS           10U
#define CONTROL_PERIOD_MS       100U
#define DISPLAY_PERIOD_MS       20U

extern QueueHandle_t        g_sensor_queue;
extern EventGroupHandle_t   g_event_group;

void APP_TasksCreate(void);

#endif /* __TASKS_H */
