#include "dht11.h"
#include "board_config.h"
#include "delay.h"

#define PULSE_TIMEOUT_US 120U

static uint8_t wait_level(BitAction level, uint32_t limit, uint32_t *edge)
{
    uint32_t start = DWT->CYCCNT;
    do
    {
        *edge = DWT->CYCCNT;
        if (GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN) == (uint8_t)level) { return 1U; }
    } while ((uint32_t)(*edge - start) < limit);
    return 0U;
}

void DHT11_Init(void)
{
    GPIO_InitTypeDef gpio;
    RCC_AHB1PeriphClockCmd(DHT11_GPIO_CLK, ENABLE);
    GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin = DHT11_GPIO_PIN;
    gpio.GPIO_Mode = GPIO_Mode_OUT;
    gpio.GPIO_OType = GPIO_OType_OD;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(DHT11_GPIO_PORT, &gpio);
}

DHT11_Result_t DHT11_Read(float *temperature, float *humidity)
{
    uint32_t cycles_per_us = SystemCoreClock / 1000000U;
    uint32_t limit = PULSE_TIMEOUT_US * cycles_per_us;
    uint32_t rise, fall, irq, start;
    uint8_t frame[5] = { 0U };
    uint8_t bit;
    DHT11_Result_t result = DHT11_BAD_FRAME;

    if (!(DWT->CTRL & 1U) || cycles_per_us == 0U) { return DHT11_BAD_FRAME; }
    GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
    start = DWT->CYCCNT;
    delay_ms(20U); /* 18–30 ms host START for DHT11. */
    irq = __get_PRIMASK();
    __disable_irq();
    GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
    if ((uint32_t)(DWT->CYCCNT - start) > 30000U * cycles_per_us) { goto done; }
    if (!wait_level(Bit_SET, limit, &rise)) { goto done; }          /* 释放后仍低：线路异常 */
    if (!wait_level(Bit_RESET, limit, &fall))
    {
        result = DHT11_NO_RESPONSE;
        goto done;
    }
    if (!wait_level(Bit_SET, limit, &rise) || !wait_level(Bit_RESET, limit, &fall)) { goto done; }
    for (bit = 0U; bit < 40U; ++bit)
    {
        uint32_t width;
        if (!wait_level(Bit_SET, limit, &rise) || !wait_level(Bit_RESET, limit, &fall)) { goto done; }
        width = fall - rise;
        if (width < 10U * cycles_per_us || width > 100U * cycles_per_us) { goto done; }
        frame[bit / 8U] = (uint8_t)((frame[bit / 8U] << 1) | (width >= 47U * cycles_per_us));
    }
    __set_PRIMASK(irq);
    return DHT11_Decode(frame, temperature, humidity);

done:
    __set_PRIMASK(irq);
    return result;
}
