/**
  ******************************************************************************
  * @file    motor.c
  * @brief   L298N 直流电机驱动（TIM4_CH1 PWM 调速 + IN1/IN2 方向控制）
  * @note    PWM 频率 1kHz（人耳可闻但电机噪声小，且低速力矩好），占空比 0~100%。
  *          ENA 悬空时 L298N 默认使能，本工程将 ENA 接 PD12(P12-27) 由 MCU 调速；
  *          方向 IN1=PD13(P12-28)、IN2=PD11(P12-23)，三根线在排针上连在一起。
  *          PD11/PD12/PD13 是 FSMC_A16/A17/A18，本工程不初始化外扩 SRAM，
  *          所以这三个脚可以安全地当普通 GPIO / TIM4_CH1 使用。
  ******************************************************************************
  */

#include "motor.h"
#include "FreeRTOS.h"
#include "task.h"

#define MOTOR_REVERSE_PAUSE_MS 300U

static int16_t s_speed = 0;
static int8_t s_last_direction;
static TickType_t s_stopped_at;

static void motor_set_direction(uint8_t forward)
{
    if (forward)
    {
        GPIO_SetBits(MOTOR_IN1_PORT, MOTOR_IN1_PIN);
        GPIO_ResetBits(MOTOR_IN2_PORT, MOTOR_IN2_PIN);
    }
    else
    {
        GPIO_ResetBits(MOTOR_IN1_PORT, MOTOR_IN1_PIN);
        GPIO_SetBits(MOTOR_IN2_PORT, MOTOR_IN2_PIN);
    }
}

static void motor_coast(void)
{
    GPIO_ResetBits(MOTOR_IN1_PORT, MOTOR_IN1_PIN);
    GPIO_ResetBits(MOTOR_IN2_PORT, MOTOR_IN2_PIN);
}

/**
  * @brief  初始化 PWM 与方向引脚
  */
void Motor_Init(void)
{
    GPIO_InitTypeDef        GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_OCInitTypeDef       TIM_OCInitStructure;

    RCC_AHB1PeriphClockCmd(MOTOR_GPIO_CLK, ENABLE);
    RCC_APB1PeriphClockCmd(MOTOR_TIM_CLK, ENABLE);

    /* PD13 / PD11：方向控制，推挽输出，默认低（停止） */
    GPIO_InitStructure.GPIO_Pin   = MOTOR_IN1_PIN | MOTOR_IN2_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
    GPIO_Init(MOTOR_IN1_PORT, &GPIO_InitStructure);
    motor_coast();

    /* PD12：TIM4_CH1 复用推挽（AF2） */
    GPIO_InitStructure.GPIO_Pin  = MOTOR_PWM_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_Init(MOTOR_PWM_PORT, &GPIO_InitStructure);
    GPIO_PinAFConfig(MOTOR_PWM_PORT, MOTOR_PWM_PINSOURCE, MOTOR_PWM_AF);

    /* TIM4：84MHz/(84) = 1MHz，period=999 -> 1kHz PWM */
    TIM_TimeBaseStructure.TIM_Prescaler     = 84 - 1;
    TIM_TimeBaseStructure.TIM_CounterMode   = TIM_CounterMode_Up;
    TIM_TimeBaseStructure.TIM_Period        = MOTOR_PWM_PERIOD;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(MOTOR_TIM, &TIM_TimeBaseStructure);

    TIM_OCInitStructure.TIM_OCMode      = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_Pulse       = 0;
    TIM_OCInitStructure.TIM_OCPolarity  = TIM_OCPolarity_High;
    TIM_OC1Init(MOTOR_TIM, &TIM_OCInitStructure);
    TIM_OC1PreloadConfig(MOTOR_TIM, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(MOTOR_TIM, ENABLE);

    TIM_SetCompare1(MOTOR_TIM, 0);
    TIM_Cmd(MOTOR_TIM, ENABLE);

    s_speed = 0;
    s_last_direction = 0;
}

/**
  * @brief  设置转速与方向
  * @param  speed: -100 ~ +100，正数为正转，负数为反转，0 为停止（滑行）
  */
void Motor_SetSpeed(int16_t speed)
{
    uint16_t compare;
    int8_t direction;

    if (speed > 100)  { speed = 100; }
    if (speed < -100) { speed = -100; }
    if (speed == s_speed) { return; }

    if (speed == 0)
    {
        Motor_Stop();
        return;
    }

    direction = speed > 0 ? 1 : -1;
    if (s_last_direction != 0 && direction != s_last_direction)
    {
        if (s_speed != 0) { Motor_Stop(); return; }
        if ((TickType_t)(xTaskGetTickCount() - s_stopped_at) < pdMS_TO_TICKS(MOTOR_REVERSE_PAUSE_MS))
        {
            return;
        }
    }
    motor_set_direction(direction > 0);
    s_speed = speed;
    s_last_direction = direction;
    compare = (uint16_t)(((uint32_t)(speed < 0 ? -speed : speed) * (MOTOR_PWM_PERIOD + 1U)) / 100U);
    TIM_SetCompare1(MOTOR_TIM, compare);
}

/**
  * @brief  立即停止（滑行）
  */
void Motor_Stop(void)
{
    if (s_speed != 0) { s_stopped_at = xTaskGetTickCount(); }
    s_speed = 0;
    TIM_SetCompare1(MOTOR_TIM, 0);
    motor_coast();
}

/**
  * @brief  读取当前设定转速（-100~100）
  */
int16_t Motor_GetSpeed(void)
{
    return s_speed;
}
