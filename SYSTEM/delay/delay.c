/**
  ******************************************************************************
  * @file    delay.c
  * @brief   基于 DWT 周期计数器的精确延时（不占用任何定时器，与 FreeRTOS 无冲突）
  * @note    FreeRTOS 环境下 delay_ms() 在调度器运行时会自动改用 vTaskDelay，
  *          避免高优先级任务忙等阻塞调度；调度器未启动时退化为忙等。
  ******************************************************************************
  */

#include "delay.h"
#include "FreeRTOS.h"
#include "task.h"

#define DWT_CTRL_CYCCNTENA      (1UL << 0)
#define DEMCR_TRCENA            (1UL << 24)

static uint8_t s_dwt_ready = 0;

/**
  * @brief  使能 DWT 周期计数器
  */
void Delay_Init(void)
{
    CoreDebug->DEMCR |= DEMCR_TRCENA;   /* 使能跟踪单元 */
    DWT->CYCCNT = 0;
    DWT->CTRL  |= DWT_CTRL_CYCCNTENA;   /* 使能周期计数器 */
    s_dwt_ready = (DWT->CTRL & DWT_CTRL_CYCCNTENA) ? 1 : 0;
}

/**
  * @brief  忙等指定 CPU 周期数
  */
static void delay_cycles(uint32_t cycles)
{
    uint32_t start, last, now;

    if (s_dwt_ready == 0)
    {
        /* DWT 不可用时退化为粗略循环（仅用于极端降级场景） */
        volatile uint32_t i = cycles / 6U;
        while (i--) { __NOP(); }
        return;
    }

    start = DWT->CYCCNT;
    last  = start;
    while ((DWT->CYCCNT - start) < cycles)
    {
        now = DWT->CYCCNT;
        /* 检测计数器是否被意外关闭或倒退 */
        if (now < last && (start - now) > 0x7FFFFFFFU) { break; }
        last = now;
    }
}

/**
  * @brief  微秒级延时（忙等，可用于中断中）
  * @param  us: 延时微秒数
  */
void delay_us(uint32_t us)
{
    uint32_t cycles = (uint32_t)(((uint64_t)us * (SystemCoreClock / 1000000U)));
    delay_cycles(cycles);
}

/**
  * @brief  毫秒级忙等延时（不释放 CPU）
  */
void delay_ms_block(uint32_t ms)
{
    while (ms--)
    {
        delay_cycles(SystemCoreClock / 1000U);
    }
}

/**
  * @brief  毫秒延时
  * @note   调度器已运行时使用 vTaskDelay 让出 CPU；否则忙等
  */
void delay_ms(uint32_t ms)
{
#if (INCLUDE_xTaskGetSchedulerState == 1)
    if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
    {
        if (ms == 0U) { ms = 1U; }
        vTaskDelay(pdMS_TO_TICKS(ms));
        return;
    }
#endif
    delay_ms_block(ms);
}
