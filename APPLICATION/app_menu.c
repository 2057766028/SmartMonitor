/**
  ******************************************************************************
  * @file    app_menu.c
  * @brief   4×4 矩阵键盘页面导航与菜单操作
  ******************************************************************************
  */

#include "app_menu.h"
#include "app_config.h"
#include "alarm_service.h"
#include <string.h>
#include <stdio.h>

static UiState_t s_ui;

static void ui_mark_dirty(void)
{
    s_ui.dirty = 1;
}

static float param_step(uint8_t idx)
{
    switch (idx)
    {
        case PARAM_TEMP_TH:
        case PARAM_TEMP_OFF: return 0.5f;
        default:             return 1.0f;
    }
}

static void goto_page(uint8_t page)
{
    s_ui.page    = page;
    s_ui.cursor  = 0;
    s_ui.editing = 0;
    ui_mark_dirty();
}

static void page_step(int8_t dir)
{
    int8_t np = (int8_t)s_ui.page + dir;
    if (np < 0) { np = (int8_t)UI_PAGE_NUM - 1; }
    if (np >= (int8_t)UI_PAGE_NUM) { np = 0; }
    goto_page((uint8_t)np);
}

/*------------------------------------------------------------------------------
 * 参数页
 *----------------------------------------------------------------------------*/
static void move_selection(int8_t dir, uint8_t count)
{
    int8_t next = (int8_t)s_ui.cursor + dir;
    if (next < 0 || next >= (int8_t)count) { return; }
    s_ui.cursor = (uint8_t)next;
    ui_mark_dirty();
}

static void manual_on_ok(void)
{
    SystemParam_t *p = AppConfig_Get();

    switch (s_ui.cursor)
    {
        case MANUAL_ITEM_FAN:
            p->manual_fan = !p->manual_fan;
            break;
        case MANUAL_ITEM_BUZZER:
            p->manual_buzzer = !p->manual_buzzer;
            break;
        case MANUAL_ITEM_LIGHT:
            p->manual_light = !p->manual_light;
            break;
        default:
            return;
    }
    ui_mark_dirty();
}

/*------------------------------------------------------------------------------
 * 对外接口
 *----------------------------------------------------------------------------*/
void AppMenu_Init(void)
{
    memset(&s_ui, 0, sizeof(s_ui));
    s_ui.page  = UI_PAGE_MAIN;
    s_ui.dirty = 1;
}

UiState_t *AppMenu_GetUi(void)
{
    return &s_ui;
}

uint8_t AppMenu_IsEditing(void)
{
    return s_ui.editing;
}

void AppMenu_SetToast(const char *msg, uint16_t ms)
{
    if (msg == NULL) { return; }
    strncpy(s_ui.toast, msg, sizeof(s_ui.toast) - 1U);
    s_ui.toast[sizeof(s_ui.toast) - 1U] = '\0';
    s_ui.toast_ms = ms;
    s_ui.dirty = 1;
}

void AppMenu_Handle(char key)
{
    int8_t dir = key == '2' ? -1 : (key == '8' ? 1 : 0);

    if (key == '1' || key == '3')
    {
        if (!s_ui.editing) { page_step(key == '1' ? -1 : 1); }
        return;
    }
    if (key == '*')
    {
        if (s_ui.editing)
        {
            s_ui.editing = 0U;
            AppMenu_SetToast("已取消", 800U);
        }
        else if (s_ui.page != UI_PAGE_MAIN) { goto_page(UI_PAGE_MAIN); }
        return;
    }
    if (dir != 0)
    {
        if (s_ui.editing)
        {
            s_ui.edit_value = AppConfig_ClampParam(s_ui.cursor,
                s_ui.edit_value - dir * param_step(s_ui.cursor));
            ui_mark_dirty();
        }
        else if (s_ui.page == UI_PAGE_PARAM)
        {
            move_selection(dir, PARAM_NUM);
        }
        else if (s_ui.page == UI_PAGE_MANUAL)
        {
            move_selection(dir, MANUAL_ITEM_NUM);
        }
        return;
    }
    if (key != '#') { return; }

    switch (s_ui.page)
    {
        case UI_PAGE_MAIN:
            AlarmService_ClearLatch();
            AppMenu_SetToast("报警已确认", 800U);
            break;

        case UI_PAGE_PARAM:
            if (!s_ui.editing)
            {
                s_ui.editing = 1U;
                s_ui.edit_value = AppConfig_GetParam(s_ui.cursor);
                ui_mark_dirty();
                break;
            }

            s_ui.editing = 0U;
            AppConfig_SetParam(s_ui.cursor, s_ui.edit_value);
            if (AppConfig_Save() == 0U) { AppMenu_SetToast("参数已保存", 900U); }
            else { AppMenu_SetToast("RAM only", 1200U); }
            break;

        case UI_PAGE_MANUAL:
            manual_on_ok();
            break;

        default:
            break;
    }
}

void AppMenu_Tick(uint16_t elapsed_ms)
{
    if (s_ui.toast_ms > 0U)
    {
        if (s_ui.toast_ms > elapsed_ms) { s_ui.toast_ms = (uint16_t)(s_ui.toast_ms - elapsed_ms); }
        else                            { s_ui.toast_ms = 0U; s_ui.toast[0] = '\0'; ui_mark_dirty(); }
    }
}
