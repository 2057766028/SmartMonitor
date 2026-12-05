/**
  ******************************************************************************
  * @file    main.c
  * @brief   智能环境监测与安全联动系统 —— 主程序（V2.1）
  *          平台：启明欣欣 IMT407G V6.1 | SPL | FreeRTOS
	******************************************************************************
  */

#include "stm32f4xx.h"
#include "board_config.h"
#include "sys.h"
#include "delay.h"
#include "usart.h"

#include "fsmc.h"
#include "lcd.h"
#include "i2c.h"
#include "eeprom.h"
#include "adc.h"
#include "dht11.h"
#include "light.h"
#include "motor.h"
#include "buzzer.h"
#include "led.h"

#include "app_config.h"
#include "app_monitor.h"
#include "app_menu.h"
#include "app_alarm.h"
#include "app_control.h"
#include "alarm_service.h"

#include "FreeRTOS.h"
#include "task.h"
#include "tasks.h"

/*------------------------------------------------------------------------------
 * FreeRTOS 钩子
 *----------------------------------------------------------------------------*/
void vAssertFailed(const char *file, int line)
{
    taskDISABLE_INTERRUPTS();
    USART_SendString("\r\n[ASSERT] ");
    USART_SendString((file != NULL) ? file : "?");
    USART_Printf(":%d\r\n", line);
    for (;;) { }
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    taskDISABLE_INTERRUPTS();
    USART_SendString("\r\n[FATAL] stack overflow: ");
    USART_SendString((pcTaskName != NULL) ? pcTaskName : "?");
    USART_SendString("\r\n");
    for (;;) { }
}

void vApplicationMallocFailedHook(void)
{
    taskDISABLE_INTERRUPTS();
    USART_SendString("\r\n[FATAL] malloc failed, increase configTOTAL_HEAP_SIZE\r\n");
    for (;;) { }
}

/*------------------------------------------------------------------------------
 * 开机画面
 *----------------------------------------------------------------------------*/
#define Boot_Screen AppMonitor_BootLine

/*------------------------------------------------------------------------------
 * 上电自检
 *----------------------------------------------------------------------------*/
static uint8_t Test_Analog(const char *name, uint8_t channel)
{
    uint16_t raw;
    if (!ADCx_ReadAverageChecked(channel, 4U, &raw) || raw <= 4U || raw >= 4091U)
    {
        LOG("%s: ADC timeout or out of range", name);
        return 2U;
    }
    LOG("%s: ADC %u, pin %u mV (verify response with sensor connected)",
        name, (unsigned)raw, (unsigned)ADCx_ToMillivolt(raw));
    return 1U;
}

static void Board_SelfTest(void)
{
    uint8_t  ok = 0;
    uint8_t  smoke, light;
    uint16_t lcd_id;

    LOG("---- self test ----");

    /* LCD */
    lcd_id = LCD_ReadID();
    if (lcd_id == 0x9341U) { LOG("TFT LCD  : ILI9341 OK (id=0x%04X)", lcd_id); }
    else                   { LOG("TFT LCD  : unknown id=0x%04X (driver assumes ILI9341)", lcd_id); }
    Boot_Screen(lcd_id == 0x9341U ? "TFT LCD  ILI9341  OK" : "TFT LCD  ID 未知", 1,
                lcd_id == 0x9341U ? UI_OK : UI_WARN);

    /* EEPROM（板载 I2C1: PB8/PB9） */
    ok = (EEPROM_Probe() == 0U) ? 1U : 0U;
    LOG("AT24C02  : %s (param %s)", ok ? "OK" : "NO ACK",
        AppConfig_EepromReady() ? "loaded" : "default");
    Boot_Screen(ok ? "AT24C02  OK" : "AT24C02  未检测到", 2, ok ? UI_OK : UI_ALARM);

    LOG("DHT11    : PA15, automatic scan after power-up settling");
    Boot_Screen("DHT11  待测", 3, UI_WARN);

    smoke = Test_Analog("MQ-2 (PF4)", MQ2_ADC_CHANNEL);
    light = Test_Analog("LDR (PF3)", LDR_ADC_CHANNEL);
    Boot_Screen(smoke == 1U && light == 1U ? "ADC  采样 OK" : "ADC  数据无效",
                4, smoke == 1U && light == 1U ? UI_OK : UI_WARN);

    LOG("---- self test done ----");
}

/*------------------------------------------------------------------------------
 * 主函数
 *----------------------------------------------------------------------------*/
int main(void)
{

    /* 1. 系统基础 */
    Sys_Clock_Init();
    Sys_NVIC_Init();
    Delay_Init();

    /* 2. 调试串口（板上 CH340，插 USB 线即可） */
    USART_DebugInit(DEBUG_USART_BAUDRATE);
    LOG_RAW("\r\n==============================================\r\n");
    LOG_RAW(" Smart Environment Monitor  V2.1\r\n");
    LOG_RAW(" Board: QIMINGXINXIN IMT407G V6.1\r\n");
    LOG_RAW(" MCU  : STM32F407ZGT6  SPL + FreeRTOS\r\n");
    LOG_RAW("==============================================\r\n");
    LOG("SYSCLK = %lu Hz", (unsigned long)SystemCoreClock);

    /* 3. 显示（FSMC + 板载 TFT） */
    FSMC_Init();
    if (LCD_Init() != 0U)
    {
        LOG("LCD init: unknown panel id, continue with ILI9341 driver");
    }
    AppMonitor_BootStart();

    /* 4. 总线与外设 */
    (void)I2C_BusInit();        /* 硬件 I2C1：板载 AT24C02 */
    ADCx_Init();                /* ADC3：PF3 / PF4        */
    DHT11_Init();               /* PA15：DHT11 温湿度 */

    /* 5. 执行器先置安全状态 */
    Motor_Init();
    Buzzer_Init();
    LED_Init();
    Motor_Stop();
    Buzzer_SetState(0);

    /* 6. 应用层 */
    AppConfig_Init();
    AppMonitor_Init();
    AppMenu_Init();
    AppAlarm_Init();
    LOG("param: smoke=%u%% temp=%.1f light=%u%%",
        (unsigned)Sensor_SmokePercent(AppConfig_Get()->smoke_on), AppConfig_Get()->temp_on,
        (unsigned)AppConfig_Get()->light_on);

    Board_SelfTest();
    LED_Set(LED_LIGHT, 1U);
    Buzzer_Beep(60U);
    LED_Set(LED_LIGHT, 0U);

    /* 7. 启动 RTOS */
    LOG("starting scheduler ...");
    APP_TasksCreate();
    vTaskStartScheduler();

    for (;;)
    {
        LED_All(1);
        delay_ms_block(200);
        LED_All(0);
        delay_ms_block(200);
    }
}
