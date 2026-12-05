/**
  ******************************************************************************
  * @file    board_config.h
  * @brief   启明欣欣 IMT407G V6.1 板级配置（唯一硬件描述源）
  *
  * 引脚依据：启明欣欣 IMT407G(高配版) 原理图 V3.1（三页，逐脚核对）；
  *          与 V6.1 若有出入，只需改本文件。
  *
  * ============================ 板载资源占用表 ============================
  *  【显示】J3  TFTLCD 32P FPC
  *      FSMC_D0~D15 : PD14 PD15 PD0 PD1 PE7 PE8 PE9 PE10 PE11 PE12 PE13 PE14 PE15
  *      FSMC_NE4    : PG12      FSMC_NOE : PD4      FSMC_NWE : PD5
  *      FSMC_A12(RS): PG2       LCD_BL   : PF10（高电平点亮）
  *  【存储】
  *      AT24C02  : PB8=SCL PB9=SDA（板上 R17/R18 4.7k 上拉）
  *      W25Q128  : PB3=CLK PB4=MISO PB5=MOSI + 片选 PG8
  *      TF 卡    : PC8~PC12（SDIO）
  *      SRAM     : 与本工程无关，已不初始化（PF0~PF5/PG0~PG5/PG10/PE0/PE1/PD11~PD13 全部让出）
  *  【人机】
  *      蜂鸣器 PG7（原理图丝印误写 "BEED"）| LED0 PE3 | LED1 PE4 | LED2 PG9（低电平亮）
  *      KEY0 PF9 / KEY1 PF8 / KEY2 PF7 / KEY3 PF6（五向摇杆四方向，按下为低）
  *      HS0038 红外接收 PE2（38kHz 遥控，本工程不用）
  *  【通信/其它】
  *      USART1 : PA9/PA10（板载 CH340→USB，调试口）
  *      USART2 : PA2/PA3  -> 板载 MAX485（RS485）
  *      USART3 : PB10/PB11 -> 蓝牙/WIFI 模块口 P13
  *      UART4  : PA0/PA1  -> WIFI 模块口 P16
  *      USB    : PA11/PA12 | CAN2 : PB12/PB13 | I2S : PC0~PC3（WM8978）
  *      以太网 : DP83848，RMII 占用 PA1 PA2 PA7 PC1 PC4 PC5 PB11 PB12 PB13
  *      摄像头 : DCMI 占用 PA4 PA6 PB6 PB7 PC6~PC11 PE5 PE6 …（P18 排针）
  *      触摸屏 : T_CLK=PA5 T_CS=PB0 T_MOSI=PB1 T_MISO=PB2 T_PEN=PF11
  *      DHT11: PA15（板载 3P 排针 P8，板上已有 R49 4.7k 上拉）
  *
  *  ==> 结论：PA0~PA7 / PB0~PB15 / PC0~PC12 / PE2~PE15 基本被占满，
  *      可自由使用且已引到排针的只有 PF0~PF5、PF12~PF15、PG0~PG5、PD11~PD13。
  *      本工程的外接信号全部落在这些脚上（见第 5、6 节）。
  * =======================================================================
  ******************************************************************************
  */

#ifndef __BOARD_CONFIG_H
#define __BOARD_CONFIG_H

#include "stm32f4xx.h"

/*==============================================================================
 * 0. 板卡标识与时钟
 *============================================================================*/
#define BOARD_NAME              "IMT407G V6.1"
#define BOARD_HSE_HZ            8000000U
#define BOARD_SYSCLK_HZ         168000000U
#define BOARD_APB1_TIMER_HZ     84000000U

/*==============================================================================
 * 1. 板载 TFT LCD（IMT2.8TFTLCD，16 位 8080 + FSMC Bank1 NE4）
 *    RS 由 FSMC_A12(PG2) 决定；CPU 地址位 13 对应 FSMC_A12
 *    （HADDR[25:1] -> FSMC_A[24:0]），故 0x2000 偏移即为写数据
 *============================================================================*/
#define LCD_BASE_ADDR           0x6C000000UL
#define LCD_CMD_ADDR            (*(volatile uint16_t *)(LCD_BASE_ADDR))
#define LCD_DATA_ADDR           (*(volatile uint16_t *)(LCD_BASE_ADDR | 0x2000UL))
#define LCD_WIDTH               320U            /* 横屏，MV=1 */
#define LCD_HEIGHT              240U
#define LCD_MADCTL_VAL          0x68U           /* MX + MV + BGR，修正横屏镜像 */

/* 背光：PF10，高电平点亮 */
#define LCD_BL_GPIO_PORT        GPIOF
#define LCD_BL_GPIO_PIN         GPIO_Pin_10
#define LCD_BL_GPIO_CLK         RCC_AHB1Periph_GPIOF


/*==============================================================================
 * 2. 板载人机接口（本工程主用，无需外接线）
 *============================================================================*/
/* 蜂鸣器：PG7 -> R45 1K -> S8050，高电平响 */
#define BEEP_GPIO_PORT          GPIOG
#define BEEP_GPIO_PIN           GPIO_Pin_7
#define BEEP_GPIO_CLK           RCC_AHB1Periph_GPIOG
#define BEEP_ON_LEVEL           Bit_SET

/* LED0/LED1/LED2：阳极经 510R 接 3.3V，低电平点亮 */
#define LED0_GPIO_PORT          GPIOE
#define LED0_GPIO_PIN           GPIO_Pin_3
#define LED0_GPIO_CLK           RCC_AHB1Periph_GPIOE

#define LED1_GPIO_PORT          GPIOE
#define LED1_GPIO_PIN           GPIO_Pin_4
#define LED1_GPIO_CLK           RCC_AHB1Periph_GPIOE

#define LED2_GPIO_PORT          GPIOG
#define LED2_GPIO_PIN           GPIO_Pin_9
#define LED2_GPIO_CLK           RCC_AHB1Periph_GPIOG

#define LED_ACTIVE_LOW          1

/* 无源 4×4 矩阵。R1~R4 开漏逐行拉低，C1~C4 上拉输入。 */
#define KEYPAD_GPIO_CLK         (RCC_AHB1Periph_GPIOB | RCC_AHB1Periph_GPIOF | RCC_AHB1Periph_GPIOG)
#define KEYPAD_ROW_PORT         GPIOF
#define KEYPAD_R1_PIN           GPIO_Pin_2
#define KEYPAD_R2_PIN           GPIO_Pin_5
#define KEYPAD_R3_PIN           GPIO_Pin_14
#define KEYPAD_R4_PIN           GPIO_Pin_15
#define KEYPAD_C123_PORT        GPIOG
#define KEYPAD_C1_PIN           GPIO_Pin_0
#define KEYPAD_C2_PIN           GPIO_Pin_1
#define KEYPAD_C3_PIN           GPIO_Pin_5
#define KEYPAD_C4_PORT          GPIOB  /* P13 的 USART3 TX，串口模块须空置 */
#define KEYPAD_C4_PIN           GPIO_Pin_10

/*==============================================================================
 * 3. 板载存储器：AT24C02 走硬件 I2C1（PB8/PB9，板上自带 4.7k 上拉）
 *    注意：PB8/PB9 在原理图上同时标注为 CAN1_RX/CAN1_TX 并引到 P21(Pin5/6)，
 *    但板上 CAN1 没有收发器（唯一的 TJA1050 属于 CAN2），所以 I2C1 可放心使用。
 *============================================================================*/
#define I2C_GPIO_PORT           GPIOB
#define I2C_GPIO_CLK            RCC_AHB1Periph_GPIOB
#define I2C_SCL_PIN             GPIO_Pin_8
#define I2C_SDA_PIN             GPIO_Pin_9
#define I2C_SCL_PINSOURCE       GPIO_PinSource8
#define I2C_SDA_PINSOURCE       GPIO_PinSource9
#define I2C_GPIO_AF             GPIO_AF_I2C1
#define I2C_INSTANCE            I2C1
#define I2C_CLK                 RCC_APB1Periph_I2C1
#define I2C_SPEED_HZ            400000U

#define EEPROM_I2C_ADDR7        0x50
#define EEPROM_PAGE_SIZE        8U
#define EEPROM_SIZE_BYTES       256U

/*==============================================================================
 * 4. 温湿度：DHT11，DATA 接 PA15，3.3 V 上拉
 *============================================================================*/
#define DHT11_GPIO_PORT         GPIOA
#define DHT11_GPIO_PIN          GPIO_Pin_15
#define DHT11_GPIO_CLK          RCC_AHB1Periph_GPIOA
#define DHT11_INTERVAL_MS       2500U

/*==============================================================================
 * 5. 外接传感器（全部接在 P7 / P12 这两组排针上）
 *============================================================================*/
#define ADC_VREF                3.30f

/* MQ-2 烟雾：AO(0~5V) 经 R1 10k / R2 15k 分压 -> PF4  (P7-22, ADC3_IN14) */
#define MQ2_GPIO_PORT           GPIOF
#define MQ2_GPIO_PIN            GPIO_Pin_4
#define MQ2_GPIO_CLK           RCC_AHB1Periph_GPIOF
#define MQ2_ADC                 ADC3
#define MQ2_ADC_CHANNEL         ADC_Channel_14
#define MQ2_DIV_RATIO           0.60f       /* 15 / (10 + 15) */
#define MQ2_ADC_MAX             4095U
/* ADC raw at 5 V AO after the documented 10 kΩ / 15 kΩ divider. */
#define MQ2_ADC_AT_100_PCT      3723U

/* 光敏 GL5528：3.3V - R 10k - PF3 - LDR - GND   (P7-18, ADC3_IN9) */
#define LDR_GPIO_PORT           GPIOF
#define LDR_GPIO_PIN            GPIO_Pin_3
#define LDR_GPIO_CLK           RCC_AHB1Periph_GPIOF
#define LDR_ADC                 ADC3
#define LDR_ADC_CHANNEL         ADC_Channel_9
#define LDR_ADC_BRIGHT_LOW      1U /* 亮时 ADC 电压下降；如果模块亮时电压升高，改为 0 */

/*==============================================================================
 * 6. 外接执行器 L298N（P12 第 23/27/28 脚，三根线挨在一起）
 *    ENA=PD12 (TIM4_CH1, AF2, PWM)   IN1=PD13   IN2=PD11
 *    注意：PD11/PD12/PD13 是 FSMC_A16/A17/A18，只给外扩 SRAM 用，
 *          本工程不初始化 SRAM，因此可以安全挪用。
 *============================================================================*/
#define MOTOR_PWM_PORT          GPIOD
#define MOTOR_PWM_PIN           GPIO_Pin_12
#define MOTOR_PWM_CLK           RCC_AHB1Periph_GPIOD
#define MOTOR_PWM_PINSOURCE     GPIO_PinSource12
#define MOTOR_PWM_AF            GPIO_AF_TIM4
#define MOTOR_TIM               TIM4
#define MOTOR_TIM_CLK           RCC_APB1Periph_TIM4
#define MOTOR_PWM_PERIOD        999U            /* 84MHz/84/1000 = 1kHz */

#define MOTOR_IN1_PORT          GPIOD
#define MOTOR_IN1_PIN           GPIO_Pin_13
#define MOTOR_IN2_PORT          GPIOD
#define MOTOR_IN2_PIN           GPIO_Pin_11
#define MOTOR_GPIO_CLK          RCC_AHB1Periph_GPIOD

/*==============================================================================
 * 7. 调试串口 USART1（板载 CH340，插 USB 线即可）
 *============================================================================*/
#define DEBUG_USART             USART1
#define DEBUG_USART_CLK         RCC_APB2Periph_USART1
#define DEBUG_USART_GPIO_PORT   GPIOA
#define DEBUG_USART_GPIO_CLK    RCC_AHB1Periph_GPIOA
#define DEBUG_USART_TX_PIN      GPIO_Pin_9
#define DEBUG_USART_TX_PINSOURCE GPIO_PinSource9
#define DEBUG_USART_RX_PIN      GPIO_Pin_10
#define DEBUG_USART_RX_PINSOURCE GPIO_PinSource10
#define DEBUG_USART_AF          GPIO_AF_USART1
#define DEBUG_USART_BAUDRATE    115200U

/*==============================================================================
 * 8. 默认阈值
 *============================================================================*/
#define DEF_SMOKE_ADC_ON        1800U
#define DEF_SMOKE_ADC_OFF       1400U
#define DEF_TEMP_ON             45.0f
#define DEF_TEMP_OFF            40.0f
#define DEF_LIGHT_ON            25U
#define DEF_LIGHT_OFF           35U

#endif /* __BOARD_CONFIG_H */
