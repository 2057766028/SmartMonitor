/**
  ******************************************************************************
  * @file    buzzer.c
  * @brief   板载蜂鸣器驱动（PG7 -> R45 1K -> S8050 基极，高电平响）
  ******************************************************************************
  */

#include "buzzer.h"
#include "delay.h"

void Buzzer_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_AHB1PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    gpio.GPIO_Pin   = BEEP_GPIO_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_OUT;
    gpio.GPIO_OType = GPIO_OType_PP;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    gpio.GPIO_PuPd  = GPIO_PuPd_NOPULL;
    GPIO_Init(BEEP_GPIO_PORT, &gpio);

    Buzzer_SetState(0);
}

void Buzzer_SetState(uint8_t enable)
{
    uint8_t level;

    level = enable ? ((BEEP_ON_LEVEL == Bit_SET) ? 1U : 0U)
                   : ((BEEP_ON_LEVEL == Bit_SET) ? 0U : 1U);
    GPIO_WriteBit(BEEP_GPIO_PORT, BEEP_GPIO_PIN, level ? Bit_SET : Bit_RESET);
}

/**
  * @brief  阻塞式鸣叫（仅上电自检用）
  */
void Buzzer_Beep(uint16_t ms)
{
    Buzzer_SetState(1);
    delay_ms_block(ms);
    Buzzer_SetState(0);
}
