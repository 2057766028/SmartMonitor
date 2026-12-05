/**
  ******************************************************************************
  * @file    fsmc.c
  * @brief   FSMC 初始化：仅驱动板载 TFT LCD（Bank1 NE4）
  * @note    IMT407G 上 LCD 与外扩 SRAM 共用 FSMC 总线，靠片选区分：
  *          - NE4 (0x6C000000) -> LCD，RS 由 A12(=PG2) 决定
  *          - NE3 (0x68000000) -> IS62WV51216（本工程不使用）
  *          只配置 LCD 真正用到的引脚，绝不碰 A0~A18/NBL 等 SRAM 地址线，
  *          这样 PF0~PF5 / PG0~PG5 / PG10 / PD11~PD13 / PE0~PE1 才能腾出来
  *          给 MPU6050 软件 I2C、模拟输入、电机与超声波使用。
  ******************************************************************************
  */

#include "fsmc.h"
#include "delay.h"

typedef struct
{
    GPIO_TypeDef *port;
    uint16_t      pins;
    uint32_t      clk;
} FSMC_PinGroup_t;

/* 仅 LCD 使用的 FSMC 引脚（数据 + 控制），不含任何 SRAM 地址线 */
static const FSMC_PinGroup_t s_fsmc_pins[] =
{
    { GPIOD, GPIO_Pin_0  | GPIO_Pin_1  | GPIO_Pin_4  | GPIO_Pin_5,                     RCC_AHB1Periph_GPIOD },
    { GPIOD, GPIO_Pin_14 | GPIO_Pin_15,                                                 RCC_AHB1Periph_GPIOD },
    { GPIOE, GPIO_Pin_7  | GPIO_Pin_8  | GPIO_Pin_9  | GPIO_Pin_10 | GPIO_Pin_11 |
             GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15,                     RCC_AHB1Periph_GPIOE },
    { GPIOG, GPIO_Pin_2  | GPIO_Pin_12,                                                 RCC_AHB1Periph_GPIOG },
};

/**
  * @brief  把 LCD 用到的 FSMC 引脚配置为复用推挽
  */
static void fsmc_gpio_config(void)
{
    GPIO_InitTypeDef gpio;
    uint8_t i, j;
    uint16_t bit;

    for (i = 0; i < sizeof(s_fsmc_pins) / sizeof(s_fsmc_pins[0]); i++)
    {
        RCC_AHB1PeriphClockCmd(s_fsmc_pins[i].clk, ENABLE);

        gpio.GPIO_Mode  = GPIO_Mode_AF;
        gpio.GPIO_OType = GPIO_OType_PP;
        gpio.GPIO_Speed = GPIO_Speed_50MHz;
        gpio.GPIO_PuPd  = GPIO_PuPd_UP;
        gpio.GPIO_Pin   = s_fsmc_pins[i].pins;
        GPIO_Init(s_fsmc_pins[i].port, &gpio);

        /* 逐个设置 AF12(FSMC) */
        for (j = 0; j < 16; j++)
        {
            bit = (uint16_t)(1U << j);
            if (s_fsmc_pins[i].pins & bit)
            {
                GPIO_PinAFConfig(s_fsmc_pins[i].port, (uint8_t)j, GPIO_AF_FSMC);
            }
        }
    }
}

/**
  * @brief  FSMC 初始化（只开 NE4 = LCD）
  */
void FSMC_Init(void)
{
    FSMC_NORSRAMInitTypeDef  init;
    FSMC_NORSRAMTimingInitTypeDef read_timing;
    FSMC_NORSRAMTimingInitTypeDef write_timing;

    RCC_AHB3PeriphClockCmd(RCC_AHB3Periph_FSMC, ENABLE);

    fsmc_gpio_config();

    /* ---------------- TFT LCD：NE4，读慢写快 ---------------- */
    /* HCLK=168 MHz。ILI9341 8080 写周期至少 66 ns，读 ID 周期至少 160 ns。 */
    write_timing.FSMC_AddressSetupTime       = 8;
    write_timing.FSMC_AddressHoldTime        = 0;
    write_timing.FSMC_DataSetupTime          = 24;
    write_timing.FSMC_BusTurnAroundDuration  = 0;
    write_timing.FSMC_CLKDivision            = 0;
    write_timing.FSMC_DataLatency            = 0;
    write_timing.FSMC_AccessMode             = FSMC_AccessMode_A;

    read_timing.FSMC_AddressSetupTime        = 15;
    read_timing.FSMC_AddressHoldTime         = 0;
    read_timing.FSMC_DataSetupTime           = 32;
    read_timing.FSMC_BusTurnAroundDuration   = 0;
    read_timing.FSMC_CLKDivision             = 0;
    read_timing.FSMC_DataLatency             = 0;
    read_timing.FSMC_AccessMode              = FSMC_AccessMode_A;

    init.FSMC_Bank                  = FSMC_Bank1_NORSRAM4;
    init.FSMC_DataAddressMux        = FSMC_DataAddressMux_Disable;
    init.FSMC_MemoryType            = FSMC_MemoryType_SRAM;
    init.FSMC_MemoryDataWidth       = FSMC_MemoryDataWidth_16b;
    init.FSMC_BurstAccessMode       = FSMC_BurstAccessMode_Disable;
    init.FSMC_AsynchronousWait      = FSMC_AsynchronousWait_Disable;
    init.FSMC_WaitSignalPolarity    = FSMC_WaitSignalPolarity_Low;
    init.FSMC_WrapMode              = FSMC_WrapMode_Disable;
    init.FSMC_WaitSignalActive      = FSMC_WaitSignalActive_BeforeWaitState;
    init.FSMC_WriteOperation        = FSMC_WriteOperation_Enable;
    init.FSMC_WaitSignal            = FSMC_WaitSignal_Disable;
    init.FSMC_ExtendedMode          = FSMC_ExtendedMode_Enable;   /* 读写分开配 */
    init.FSMC_WriteBurst            = FSMC_WriteBurst_Disable;
    init.FSMC_ReadWriteTimingStruct = &read_timing;
    init.FSMC_WriteTimingStruct     = &write_timing;
    FSMC_NORSRAMInit(&init);

    FSMC_NORSRAMCmd(FSMC_Bank1_NORSRAM4, ENABLE);

    delay_us(50);
}
