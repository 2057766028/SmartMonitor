/**
  ******************************************************************************
  * @file    alarm_service.c
  * @brief   报警判定实现
  * @note    每个通道使用"超上限置位 / 低于解除阈值复位"的回差逻辑，
  *          避免测量值在阈值附近抖动导致报警反复启停。
  *          传感器故障时不产生烟雾/温度报警（数据不可信），只置 EVENT_SENSOR_ERR。
  ******************************************************************************
  */

#include "alarm_service.h"
#include <string.h>

static AlarmState_t s_state;
static uint8_t      s_smoke_on  = 0;
static uint8_t      s_temp_on   = 0;

void AlarmService_Init(void)
{
    memset(&s_state, 0, sizeof(s_state));
    s_smoke_on = 0;
    s_temp_on  = 0;
}

/**
  * @brief  评估一次快照，返回当前报警事件位
  * @note   alarm 任务每次收到新快照调用一次
  */
uint32_t AlarmService_Evaluate(const SensorData_t *data)
{
    SystemParam_t *p = AppConfig_Get();
    uint32_t mask = 0;

    if (data == NULL) { return 0UL; }

    /* 使用和屏幕相同的百分比刻度。 */
    if ((data->analog_valid & ANALOG_ENABLE_SMOKE) != 0U)
    {
        uint8_t smoke = Sensor_SmokePercent(data->mq2_adc);
        if (smoke >= Sensor_SmokePercent(p->smoke_on))       { s_smoke_on = 1; }
        else if (smoke <= Sensor_SmokePercent(p->smoke_off)) { s_smoke_on = 0; }
    }
    else { s_smoke_on = 0U; }
    if (s_smoke_on) { mask |= EVENT_SMOKE; }

    /*---------------- 温度（回差） ----------------*/
    if (data->temperature != TEMP_INVALID)
    {
        if (data->temperature >= p->temp_on)       { s_temp_on = 1; }
        else if (data->temperature <= p->temp_off) { s_temp_on = 0; }
    }
    else { s_temp_on = 0U; }
    if (s_temp_on) { mask |= EVENT_TEMP; }

    /*---------------- 传感器故障 ----------------*/
    if (data->error != 0U) { mask |= EVENT_SENSOR_ERR; }

    /*---------------- 汇总状态 ----------------*/
    s_state.active_mask  = mask & EVENT_ALL_ALARM;
    s_state.latched_mask |= s_state.active_mask;

    return mask;
}

const AlarmState_t *AlarmService_GetState(void)
{
    return &s_state;
}

/**
  * @brief  人工确认/解除锁存（按键操作调用）
  */
void AlarmService_ClearLatch(void)
{
    s_state.latched_mask = 0;
}

/**
  * @brief  报警名称（按优先级返回第一个），供界面显示
  */
const char *AlarmService_Name(uint32_t mask)
{
    if (mask & EVENT_SMOKE)     { return "烟雾"; }
    if (mask & EVENT_TEMP)      { return "温度"; }
    return "无";
}
