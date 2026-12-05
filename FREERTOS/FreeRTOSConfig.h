/**
  ******************************************************************************
  * @file    FreeRTOSConfig.h
  * @brief   FreeRTOS 配置（STM32F407ZGT6 @168MHz，Cortex-M4F，RVDS/ARM_CM4F 移植）
  * @note    使用官方移植目录：FreeRTOS/Source/portable/RVDS/ARM_CM4F
  ******************************************************************************
  */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include "stm32f4xx.h"
#include <stdint.h>

extern uint32_t SystemCoreClock;
extern void     vAssertFailed(const char *file, int line);

/*------------------------------------------------------------------------------
 * 调度器基础配置
 *----------------------------------------------------------------------------*/
#define configUSE_PREEMPTION                     1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION   1
#define configUSE_TICKLESS_IDLE                  0
#define configCPU_CLOCK_HZ                       (SystemCoreClock)
#define configTICK_RATE_HZ                       ((TickType_t)1000)
#define configMAX_PRIORITIES                     (8)
#define configMINIMAL_STACK_SIZE                 ((uint16_t)128)
#define configMAX_TASK_NAME_LEN                  (12)
#define configUSE_16_BIT_TICKS                   0
#define configIDLE_SHOULD_YIELD                  1
#define configUSE_TASK_NOTIFICATIONS             1
#define configUSE_MUTEXES                        1
#define configUSE_RECURSIVE_MUTEXES              1
#define configUSE_COUNTING_SEMAPHORES            1
#define configQUEUE_REGISTRY_SIZE                8
#define configUSE_QUEUE_SETS                     0
#define configUSE_TIME_SLICING                   1
#define configUSE_NEWLIB_REENTRANT               0
#define configENABLE_BACKWARD_COMPATIBILITY      1

/* 内存与调试 */
#define configSUPPORT_STATIC_ALLOCATION          0
#define configSUPPORT_DYNAMIC_ALLOCATION         1
#define configTOTAL_HEAP_SIZE                    ((size_t)(20 * 1024))
#define configAPPLICATION_ALLOCATED_HEAP         0
#define configCHECK_FOR_STACK_OVERFLOW           2
#define configUSE_MALLOC_FAILED_HOOK             1
#define configUSE_IDLE_HOOK                      0
#define configUSE_TICK_HOOK                      0
#define configGENERATE_RUN_TIME_STATS            0
#define configUSE_TRACE_FACILITY                 1
#define configUSE_STATS_FORMATTING_FUNCTIONS     1

/*------------------------------------------------------------------------------
 * 软件定时器
 *----------------------------------------------------------------------------*/
#define configUSE_TIMERS                         1
#define configTIMER_TASK_PRIORITY                (2)
#define configTIMER_QUEUE_LENGTH                 10
#define configTIMER_TASK_STACK_DEPTH             (configMINIMAL_STACK_SIZE * 2)

/*------------------------------------------------------------------------------
 * 按需裁剪的 API
 *----------------------------------------------------------------------------*/
#define INCLUDE_vTaskPrioritySet                 1
#define INCLUDE_uxTaskPriorityGet                1
#define INCLUDE_vTaskDelete                      1
#define INCLUDE_vTaskCleanUpResources            0
#define INCLUDE_vTaskSuspend                     1
#define INCLUDE_vTaskDelay                       1
#define INCLUDE_xTaskDelayUntil                  1
#define INCLUDE_xTaskGetSchedulerState           1
#define INCLUDE_xTaskGetCurrentTaskHandle        1
#define INCLUDE_xTaskGetIdleTaskHandle           0
#define INCLUDE_uxTaskGetStackHighWaterMark      1
#define INCLUDE_eTaskGetState                    1
#define INCLUDE_xTimerPendFunctionCall           0
#define INCLUDE_xEventGroupSetBitFromISR         1
#define INCLUDE_xSemaphoreGetMutexHolder         1

/*------------------------------------------------------------------------------
 * 中断优先级（必须与 NVIC_PriorityGroup_4 配合）
 *  Cortex-M4 用 4 位优先级；数值越小优先级越高。
 *  调用 FromISR API 的中断优先级数值必须 >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY
 *----------------------------------------------------------------------------*/
#ifdef __NVIC_PRIO_BITS
    #define configPRIO_BITS                      __NVIC_PRIO_BITS
#else
    #define configPRIO_BITS                      4
#endif

#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY          15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY     5

#define configKERNEL_INTERRUPT_PRIORITY \
    (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))

#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
    (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))

/*------------------------------------------------------------------------------
 * 中断向量映射：FreeRTOS 接管 SVC / PendSV / SysTick
 * 因此 stm32f4xx_it.c 中不能再实现这三个函数
 *----------------------------------------------------------------------------*/
#define vPortSVCHandler                          SVC_Handler
#define xPortPendSVHandler                       PendSV_Handler
#define xPortSysTickHandler                      SysTick_Handler

/* 断言：打印文件名与行号后停机，便于定位 */
#define configASSERT(x)                                                     \
    if ((x) == 0)                                                           \
    {                                                                       \
        vAssertFailed(__FILE__, __LINE__);                                  \
    }

#endif /* FREERTOS_CONFIG_H */
