/**
  ******************************************************************************
  * @file    adc.c
  * @brief   ADC3 双通道轮询采样驱动（PF3 / PF4，12bit，单次转换 + 多次平均）
  * @note    为什么用 ADC3：IMT407G 上 ADC1 的通道脚（PA0~PA7 / PB0/PB1 / PC0~PC5）
  *          全部被 USART2/USART4/DCMI/触摸屏/以太网 RMII 占用，唯一引出到排针
  *          且完全空闲的模拟输入只有 PF3(ADC3_IN9) 与 PF4(ADC3_IN14)。
  *          不使用扫描/DMA，结构简单、时序可控；单通道转换约 20us(480 周期采样)。
  ******************************************************************************
  */

#include <stddef.h>
#include "adc.h"
#include "delay.h"

#define ADC_TIMEOUT_LOOP    50000U

/**
  * @brief  ADC3 初始化：2 路模拟输入 + 独立模式
  */
void ADCx_Init(void)
{
    GPIO_InitTypeDef      GPIO_InitStructure;
    ADC_CommonInitTypeDef ADC_CommonInitStructure;
    ADC_InitTypeDef       ADC_InitStructure;

    RCC_AHB1PeriphClockCmd(MQ2_GPIO_CLK | LDR_GPIO_CLK, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC3, ENABLE);

    /* PF3 / PF4 模拟输入：必须 GPIO_Mode_AN + 无上下拉，否则影响分压精度 */
    GPIO_InitStructure.GPIO_Pin  = MQ2_GPIO_PIN | LDR_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AN;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(MQ2_GPIO_PORT, &GPIO_InitStructure);

    /* ADC 通用配置：PCLK2 84MHz / 4 = 21MHz，满足 ADC 最大时钟 36MHz */
    ADC_CommonInitStructure.ADC_Mode             = ADC_Mode_Independent;
    ADC_CommonInitStructure.ADC_Prescaler        = ADC_Prescaler_Div4;
    ADC_CommonInitStructure.ADC_DMAAccessMode    = ADC_DMAAccessMode_Disabled;
    ADC_CommonInitStructure.ADC_TwoSamplingDelay = ADC_TwoSamplingDelay_5Cycles;
    ADC_CommonInit(&ADC_CommonInitStructure);

    ADC_InitStructure.ADC_Resolution           = ADC_Resolution_12b;
    ADC_InitStructure.ADC_ScanConvMode         = DISABLE;   /* 单通道模式 */
    ADC_InitStructure.ADC_ContinuousConvMode   = DISABLE;   /* 软件触发单次 */
    ADC_InitStructure.ADC_ExternalTrigConvEdge = ADC_ExternalTrigConvEdge_None;
    ADC_InitStructure.ADC_ExternalTrigConv     = ADC_ExternalTrigConv_T1_CC1;
    ADC_InitStructure.ADC_DataAlign            = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfConversion      = 1;
    ADC_Init(MQ2_ADC, &ADC_InitStructure);

    ADC_Cmd(MQ2_ADC, ENABLE);
    delay_us(10);           /* 等待 ADC 稳定（tSTAB 约 3us） */
}

/**
  * @brief  单次读取指定通道
  * @param  channel: ADC_Channel_x
  * @retval 0~4095；超时返回 0（调用者需结合 ADCx_ReadChannelChecked 判断有效性）
  */
uint16_t ADCx_ReadChannel(uint8_t channel)
{
    uint32_t to = ADC_TIMEOUT_LOOP;

    ADC_RegularChannelConfig(MQ2_ADC, channel, 1, ADC_SampleTime_480Cycles);
    ADC_SoftwareStartConv(MQ2_ADC);

    while (ADC_GetFlagStatus(MQ2_ADC, ADC_FLAG_EOC) == RESET)
    {
        if (to-- == 0U) { return 0U; }
    }
    return ADC_GetConversionValue(MQ2_ADC);
}

/**
  * @brief  带有效性判断的单次读取
  * @param  raw: 输出原始值
  * @retval 1 有效，0 超时/无效
  */
uint8_t ADCx_ReadChannelChecked(uint8_t channel, uint16_t *raw)
{
    uint32_t to = ADC_TIMEOUT_LOOP;

    ADC_ClearFlag(MQ2_ADC, ADC_FLAG_EOC | ADC_FLAG_OVR);
    ADC_RegularChannelConfig(MQ2_ADC, channel, 1, ADC_SampleTime_480Cycles);
    ADC_SoftwareStartConv(MQ2_ADC);

    while (ADC_GetFlagStatus(MQ2_ADC, ADC_FLAG_EOC) == RESET)
    {
        if (to-- == 0U)
        {
            if (raw != NULL) { *raw = 0U; }
            return 0U;
        }
    }

    if (raw != NULL) { *raw = ADC_GetConversionValue(MQ2_ADC); }
    return 1U;
}

uint8_t ADCx_ReadAverageChecked(uint8_t channel, uint8_t n, uint16_t *raw)
{
    uint32_t sum = 0U;
    uint8_t i;
    uint16_t sample;

    if (raw == NULL || n == 0U) { return 0U; }
    /* 切换输入后先丢弃一次，避免采样电容残留前一通道的电荷。 */
    if (!ADCx_ReadChannelChecked(channel, &sample)) { return 0U; }
    for (i = 0U; i < n; ++i)
    {
        if (!ADCx_ReadChannelChecked(channel, &sample)) { return 0U; }
        sum += sample;
    }
    *raw = (uint16_t)(sum / n);
    return 1U;
}

/**
  * @brief  多次采样求平均（简单 N 次平均，抑制随机噪声）
  * @param  n: 采样次数，建议 8~32
  */
uint16_t ADCx_ReadAverage(uint8_t channel, uint8_t n)
{
    uint32_t sum = 0;
    uint8_t  i;

    if (n == 0U) { n = 1U; }
    for (i = 0; i < n; i++)
    {
        sum += ADCx_ReadChannel(channel);
    }
    return (uint16_t)(sum / n);
}

/**
  * @brief  原始值转电压（mV）
  */
uint16_t ADCx_ToMillivolt(uint16_t raw)
{
    return (uint16_t)(((uint32_t)raw * 3300U) / 4095U);
}
