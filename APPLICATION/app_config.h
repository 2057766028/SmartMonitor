/**
  ******************************************************************************
  * @file    app_config.h
  * @brief   系统参数（阈值、模式、手动设定）管理与 AT24C02 掉电保存
  ******************************************************************************
  */

#ifndef __APP_CONFIG_H
#define __APP_CONFIG_H

#include "stm32f4xx.h"

#define PARAM_MAGIC         0x534D5032UL     /* "SMP2" */
#define PARAM_VERSION       0x0200U

/* 参数索引（与菜单顺序一致） */
typedef enum
{
    PARAM_SMOKE_TH = 0,
    PARAM_SMOKE_OFF,
    PARAM_TEMP_TH,
    PARAM_TEMP_OFF,
    PARAM_LIGHT_TH,
    PARAM_LIGHT_OFF,
    PARAM_FAN_DIR,
    PARAM_NUM
} ParamIndex_t;

typedef struct
{
    uint32_t magic;
    uint16_t version;

    uint16_t smoke_on;
    uint16_t smoke_off;
    float    temp_on;
    float    temp_off;
    float    reserved_legacy[4]; /* 保留 V2.x EEPROM 字节布局 */
    uint8_t  light_on;
    uint8_t  light_off;
    uint16_t reserved_holdoff;

    uint8_t  fan_direction_code; /* 原模式字节；旧值 0/1 默认正转 */
    uint8_t  manual_fan;
    uint8_t  manual_buzzer;
    uint8_t  manual_light;

    uint16_t crc;
} SystemParam_t;

void           AppConfig_Init(void);
uint8_t        AppConfig_EepromReady(void);
SystemParam_t *AppConfig_Get(void);
void           AppConfig_LoadDefaults(void);
uint8_t        AppConfig_Save(void);
uint8_t        AppConfig_Load(void);

const char *AppConfig_ParamName(uint8_t idx);
float       AppConfig_GetParam(uint8_t idx);
float       AppConfig_ClampParam(uint8_t idx, float value);
int8_t      AppConfig_FanDirection(const SystemParam_t *params);
void        AppConfig_SetParam(uint8_t idx, float value);
void        AppConfig_FormatParam(uint8_t idx, float value, char *buf, uint8_t len);

#endif /* __APP_CONFIG_H */
