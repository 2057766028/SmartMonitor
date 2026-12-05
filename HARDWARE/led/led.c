/**
  ******************************************************************************
  * @file    led.c
  * @brief   板载 LED0/LED1/LED2 驱动（阳极经 510R 接 3.3V，低电平点亮）
  * @note    LED0(PE3) 运行心跳 / 故障；LED1(PE4) 报警；LED2(PG9) 照明联动
  ******************************************************************************
  */

#include "led.h"

typedef struct
{
    GPIO_TypeDef *port;
    uint16_t      pin;
} LED_Map_t;

static const LED_Map_t s_led[LED_NUM] =
{
    { LED0_GPIO_PORT, LED0_GPIO_PIN },
    { LED1_GPIO_PORT, LED1_GPIO_PIN },
    { LED2_GPIO_PORT, LED2_GPIO_PIN },
};

void LED_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_AHB1PeriphClockCmd(LED0_GPIO_CLK | LED1_GPIO_CLK | LED2_GPIO_CLK, ENABLE);

    gpio.GPIO_Mode  = GPIO_Mode_OUT;
    gpio.GPIO_OType = GPIO_OType_PP;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    gpio.GPIO_PuPd  = GPIO_PuPd_NOPULL;

    gpio.GPIO_Pin = LED0_GPIO_PIN;
    GPIO_Init(LED0_GPIO_PORT, &gpio);
    gpio.GPIO_Pin = LED1_GPIO_PIN;
    GPIO_Init(LED1_GPIO_PORT, &gpio);
    gpio.GPIO_Pin = LED2_GPIO_PIN;
    GPIO_Init(LED2_GPIO_PORT, &gpio);

    LED_All(0);
}

void LED_Set(uint8_t idx, uint8_t on)
{
    if (idx >= LED_NUM) { return; }

#if (LED_ACTIVE_LOW == 1)
    GPIO_WriteBit(s_led[idx].port, s_led[idx].pin, on ? Bit_RESET : Bit_SET);
#else
    GPIO_WriteBit(s_led[idx].port, s_led[idx].pin, on ? Bit_SET : Bit_RESET);
#endif
}

void LED_All(uint8_t on)
{
    uint8_t i;
    for (i = 0; i < LED_NUM; i++) { LED_Set(i, on); }
}

void LED_Toggle(uint8_t idx)
{
    if (idx >= LED_NUM) { return; }
    GPIO_WriteBit(s_led[idx].port, s_led[idx].pin,
                  GPIO_ReadOutputDataBit(s_led[idx].port, s_led[idx].pin) ? Bit_RESET : Bit_SET);
}
