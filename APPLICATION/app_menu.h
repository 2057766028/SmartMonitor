/**
  ******************************************************************************
  * @file    app_menu.h
  * @brief   TFT 界面状态管理（页面 / 光标 / 编辑态）
  * @note    本模块处理矩阵键盘事件。
  ******************************************************************************
  */

#ifndef __APP_MENU_H
#define __APP_MENU_H

#include "stm32f4xx.h"

typedef enum
{
    UI_PAGE_MAIN = 0,       /* 仪表盘：四个大数值卡片 */
    UI_PAGE_SENSOR,         /* 全部传感器明细 */
    UI_PAGE_PARAM,          /* 阈值设置 */
    UI_PAGE_MANUAL,         /* 手动控制 */
    UI_PAGE_NUM
} UiPage_t;

/* 手动页条目 */
typedef enum
{
    MANUAL_ITEM_FAN = 0,
    MANUAL_ITEM_BUZZER,
    MANUAL_ITEM_LIGHT,
    MANUAL_ITEM_NUM
} ManualItem_t;

typedef struct
{
    uint8_t  page;
    uint8_t  cursor;
    uint8_t  editing;
    uint8_t  dirty;
    float    edit_value;
    char     toast[20];
    uint16_t toast_ms;
} UiState_t;

void       AppMenu_Init(void);
void       AppMenu_Handle(char key);
UiState_t *AppMenu_GetUi(void);
void       AppMenu_Tick(uint16_t elapsed_ms);
void       AppMenu_SetToast(const char *msg, uint16_t ms);
uint8_t    AppMenu_IsEditing(void);

#endif /* __APP_MENU_H */
