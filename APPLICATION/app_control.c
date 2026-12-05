/**
  ******************************************************************************
  * @file    app_control.c
  * @brief   执行器统一控制（板载 LED/蜂鸣器 + 外接电机）
  * @note    所有执行器操作只在本模块发生，其它任务只改参数与状态。
  *          烟雾或温度报警优先启动排风，方向由设置页指定。
  *          LED 分工：LED0 心跳（运行/故障）、LED1 报警、LED2 照明联动。
  ******************************************************************************
  */

#include <stddef.h>
#include "app_control.h"
#include "app_config.h"
#include "app_alarm.h"
#include "alarm_service.h"
#include "motor.h"
#include "buzzer.h"
#include "led.h"

#define FAN_SPEED           100
#define HEARTBEAT_MS        500U

static uint8_t  s_light_state = 0;
static uint16_t s_beat_ms = 0;
static uint8_t  s_beat = 0;

void AppControl_Init(void)
{
    s_light_state = 0;
    s_beat_ms = 0;
    s_beat = 0;

    Motor_Stop();
    Buzzer_SetState(0);
    LED_All(0);
}

/**
  * @brief  执行一次联动决策（ControlTask 每 100ms 调用）
  */
void AppControl_Apply(const SensorData_t *data, uint32_t events)
{
    SystemParam_t *p = AppConfig_Get();
    uint8_t alarm_evt = (events & EVENT_ALL_ALARM) != 0UL;

    if (data == NULL || (data->analog_valid & ANALOG_ENABLE_LIGHT) == 0U) { s_light_state = 0U; }
    else if (data->light_pct <= p->light_on) { s_light_state = 1U; }
    else if (data->light_pct >= p->light_off) { s_light_state = 0U; }

    Motor_SetSpeed((alarm_evt || p->manual_fan) ? (int16_t)(FAN_SPEED * AppConfig_FanDirection(p)) : 0);
    LED_Set(LED_LIGHT, (uint8_t)(p->manual_light || s_light_state));

    /* 蜂鸣器与报警灯 */
    Buzzer_SetState(alarm_evt ? AppAlarm_BuzzerOn() : p->manual_buzzer);
    LED_Set(LED_ALARM, AppAlarm_LedOn());

    /* 运行指示灯：报警时跟随报警节奏，否则心跳；有故障时 120ms 快闪 */
    s_beat_ms = (uint16_t)(s_beat_ms + 100U);
    if (alarm_evt)
    {
        LED_Set(LED_RUN, AppAlarm_LedOn());
        s_beat_ms = 0;
    }
    else
    {
        uint16_t period = (data != NULL && data->error != 0U) ? 120U : HEARTBEAT_MS;
        if (s_beat_ms >= period) { s_beat_ms = 0; s_beat = (uint8_t)(s_beat ? 0U : 1U); }
        LED_Set(LED_RUN, s_beat);
    }
}
