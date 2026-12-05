/**
  ******************************************************************************
  * @file    app_config.c
  * @brief   系统参数管理（默认值 / 合法性检查 / AT24C02 掉电保存 / 菜单访问）
  * @note    参数存放在板载 AT24C02 的 0x00 起始处：结构体含魔术字 + 版本 + CRC16。
  *          读取失败或校验不过自动回落默认值，不会因参数区损坏导致系统异常。
  *          写入只在用户确认保存时发生，远低于 EEPROM 100 万次擦写寿命。
  ******************************************************************************
  */

#include "app_config.h"
#include "eeprom.h"
#include "board_config.h"
#include "sensor_service.h"
#include <string.h>
#include <stdio.h>
#include <stddef.h>

#define PARAM_EEPROM_ADDR   0x00U
#define PARAM_MAX_SIZE      (sizeof(SystemParam_t))

static SystemParam_t s_param;
static uint8_t       s_eeprom_ok = 0;
/*------------------------------------------------------------------------------
 * 内部工具
 *----------------------------------------------------------------------------*/
static uint16_t param_crc16(const uint8_t *data, uint32_t len)
{
    uint16_t crc = 0xFFFFU;
    uint32_t i;
    uint8_t  b;

    for (i = 0; i < len; i++)
    {
        crc ^= (uint16_t)data[i] << 8;
        for (b = 0; b < 8U; b++)
        {
            crc = (crc & 0x8000U) ? (uint16_t)((crc << 1) ^ 0x1021U) : (uint16_t)(crc << 1);
        }
    }
    return crc;
}

static uint16_t param_checksum(const SystemParam_t *p)
{
    return param_crc16((const uint8_t *)p, (uint32_t)offsetof(SystemParam_t, crc));
}

#define FAN_FORWARD_CODE 0xA1U
#define FAN_REVERSE_CODE 0xA2U

static uint16_t smoke_adc_from_percent(uint8_t percent)
{
    return (uint16_t)(((uint32_t)percent * MQ2_ADC_AT_100_PCT + 50U) / 100U);
}

int8_t AppConfig_FanDirection(const SystemParam_t *params)
{
    return params->fan_direction_code == FAN_REVERSE_CODE ? -1 : 1;
}

static void param_sanitize(SystemParam_t *p)
{
    uint8_t smoke_on = Sensor_SmokePercent(p->smoke_on);
    uint8_t smoke_off = Sensor_SmokePercent(p->smoke_off);
    if (smoke_on < 1U) { p->smoke_on = smoke_adc_from_percent(1U); smoke_on = 1U; }
    if (smoke_off >= smoke_on) { p->smoke_off = smoke_adc_from_percent((uint8_t)(smoke_on - 1U)); }

    if (!(p->temp_on >= 10.0f && p->temp_on <= 60.0f))
    {
        p->temp_on = p->temp_on > 60.0f ? 60.0f : DEF_TEMP_ON;
    }
    if (!(p->temp_off >= -20.0f && p->temp_off <= p->temp_on - 0.5f))
    {
        p->temp_off = p->temp_on - 5.0f;
    }
    if (p->light_on > 99U) { p->light_on = 99U; }
    if (p->light_off <= p->light_on || p->light_off > 100U)
    {
        p->light_off = (uint8_t)(p->light_on + 1U);
    }
    if (p->fan_direction_code != FAN_REVERSE_CODE) { p->fan_direction_code = FAN_FORWARD_CODE; }
}

/*------------------------------------------------------------------------------
 * 对外接口
 *----------------------------------------------------------------------------*/
void AppConfig_LoadDefaults(void)
{
    memset(&s_param, 0, sizeof(s_param));

    s_param.magic      = PARAM_MAGIC;
    s_param.version    = PARAM_VERSION;
    s_param.smoke_on   = DEF_SMOKE_ADC_ON;
    s_param.smoke_off  = DEF_SMOKE_ADC_OFF;
    s_param.temp_on    = DEF_TEMP_ON;
    s_param.temp_off   = DEF_TEMP_OFF;
    s_param.light_on   = DEF_LIGHT_ON;
    s_param.light_off  = DEF_LIGHT_OFF;

    s_param.manual_buzzer = 0;
    s_param.manual_light  = 0;

    s_param.crc = param_checksum(&s_param);
}

uint8_t AppConfig_Load(void)
{
    SystemParam_t tmp;

    if (EEPROM_Read(PARAM_EEPROM_ADDR, (uint8_t *)&tmp, (uint16_t)PARAM_MAX_SIZE) != 0U)
    {
        AppConfig_LoadDefaults();
        return 2U;
    }

    if (tmp.magic != PARAM_MAGIC || tmp.version != PARAM_VERSION ||
        (tmp.crc != param_checksum(&tmp) &&
         tmp.crc != param_crc16((const uint8_t *)&tmp, sizeof(tmp) - sizeof(tmp.crc))))
    {
        AppConfig_LoadDefaults();
        return 1U;
    }

    s_param = tmp;
    /* 旧固件保存过的测试开关不得在重启后启动执行器。 */
    s_param.manual_fan = 0U;
    s_param.manual_light = 0U;
    s_param.manual_buzzer = 0U;
    param_sanitize(&s_param);
    return 0U;
}

uint8_t AppConfig_Save(void)
{
    SystemParam_t tmp;

    param_sanitize(&s_param);
    tmp = s_param;
    tmp.manual_fan = 0U;
    tmp.manual_light = 0U;
    tmp.manual_buzzer = 0U;
    tmp.crc = param_checksum(&tmp);

    if (EEPROM_Write(PARAM_EEPROM_ADDR, (const uint8_t *)&tmp, (uint16_t)PARAM_MAX_SIZE) != 0U)
    {
        return 1U;
    }

    s_param.crc = tmp.crc;
    return 0U;
}

void AppConfig_Init(void)
{
    s_eeprom_ok = (EEPROM_Probe() == 0U) ? 1U : 0U;
    (void)AppConfig_Load();
}

uint8_t AppConfig_EepromReady(void)
{
    return s_eeprom_ok;
}

SystemParam_t *AppConfig_Get(void)
{
    return &s_param;
}

/*------------------------------------------------------------------------------
 * 菜单通用访问
 *----------------------------------------------------------------------------*/
const char *AppConfig_ParamName(uint8_t idx)
{
    static const char *const names[PARAM_NUM] = {
        "烟雾报警", "烟雾解除", "高温报警", "高温解除",
        "照明开启", "照明关闭", "排风方向"
    };
    return idx < PARAM_NUM ? names[idx] : "?";
}

float AppConfig_GetParam(uint8_t idx)
{
    switch (idx)
    {
        case PARAM_SMOKE_TH:  return Sensor_SmokePercent(s_param.smoke_on);
        case PARAM_SMOKE_OFF: return Sensor_SmokePercent(s_param.smoke_off);
        case PARAM_TEMP_TH:   return s_param.temp_on;
        case PARAM_TEMP_OFF:  return s_param.temp_off;
        case PARAM_LIGHT_TH:  return s_param.light_on;
        case PARAM_LIGHT_OFF: return s_param.light_off;
        case PARAM_FAN_DIR:   return AppConfig_FanDirection(&s_param) < 0 ? 1.0f : 0.0f;
        default:              return 0.0f;
    }
}

float AppConfig_ClampParam(uint8_t idx, float value)
{
    float lo, hi;
    switch (idx)
    {
        case PARAM_SMOKE_TH:  lo = AppConfig_GetParam(PARAM_SMOKE_OFF) + 1; hi = 100; break;
        case PARAM_SMOKE_OFF: lo = 0; hi = AppConfig_GetParam(PARAM_SMOKE_TH) - 1; break;
        case PARAM_TEMP_TH:
            lo = s_param.temp_off + 0.5f;
            if (lo < 10.0f) { lo = 10.0f; }
            hi = 60; break;
        case PARAM_TEMP_OFF:  lo = -20; hi = s_param.temp_on - 0.5f; break;
        case PARAM_LIGHT_TH:  lo = 0; hi = (float)s_param.light_off - 1; break;
        case PARAM_LIGHT_OFF: lo = (float)s_param.light_on + 1; hi = 100; break;
        case PARAM_FAN_DIR:   lo = 0; hi = 1; break;
        default:              return 0;
    }
    if (value < lo) { return lo; }
    if (value > hi) { return hi; }
    return value;
}

void AppConfig_SetParam(uint8_t idx, float value)
{
    value = AppConfig_ClampParam(idx, value);
    switch (idx)
    {
        case PARAM_SMOKE_TH:  s_param.smoke_on = smoke_adc_from_percent((uint8_t)value); break;
        case PARAM_SMOKE_OFF: s_param.smoke_off = smoke_adc_from_percent((uint8_t)value); break;
        case PARAM_TEMP_TH:   s_param.temp_on = value; break;
        case PARAM_TEMP_OFF:  s_param.temp_off = value; break;
        case PARAM_LIGHT_TH:  s_param.light_on = (uint8_t)value; break;
        case PARAM_LIGHT_OFF: s_param.light_off = (uint8_t)value; break;
        case PARAM_FAN_DIR:   s_param.fan_direction_code = value > 0.0f ? FAN_REVERSE_CODE : FAN_FORWARD_CODE; break;
        default: break;
    }
}

void AppConfig_FormatParam(uint8_t idx, float value, char *buf, uint8_t len)
{
    if (buf == NULL || len == 0U) { return; }
    switch (idx)
    {
        case PARAM_TEMP_TH:
        case PARAM_TEMP_OFF:
            snprintf(buf, len, "%.1f C", value);
            break;
        case PARAM_FAN_DIR:
            snprintf(buf, len, "%s", value > 0.0f ? "反转" : "正转");
            break;
        default:
            snprintf(buf, len, "%u%%", (unsigned)value);
            break;
    }
}
