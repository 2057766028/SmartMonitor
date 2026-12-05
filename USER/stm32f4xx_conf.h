/**
  ******************************************************************************
  * @file    stm32f4xx_conf.h
  * @brief   SPL 头文件聚合（只引入本工程实际用到的外设，缩短编译时间）
  ******************************************************************************
  */

#ifndef __STM32F4XX_CONF_H
#define __STM32F4XX_CONF_H

#ifdef USE_FULL_ASSERT
    #define assert_param(expr) ((expr) ? (void)0 : assert_failed((uint8_t *)__FILE__, __LINE__))
    void assert_failed(uint8_t *file, uint32_t line);
#else
    #define assert_param(expr) ((void)0)
#endif

#include "stm32f4xx_adc.h"
#include "stm32f4xx_exti.h"
#include "stm32f4xx_flash.h"
#include "stm32f4xx_fsmc.h"
#include "stm32f4xx_gpio.h"
#include "stm32f4xx_i2c.h"
#include "stm32f4xx_pwr.h"
#include "stm32f4xx_rcc.h"
#include "stm32f4xx_syscfg.h"
#include "stm32f4xx_tim.h"
#include "stm32f4xx_usart.h"
#include "stm32f4xx_misc.h"

#endif /* __STM32F4XX_CONF_H */
