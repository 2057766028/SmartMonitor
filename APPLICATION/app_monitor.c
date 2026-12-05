#include "app_monitor.h"
#include "app_menu.h"
#include "app_config.h"
#include "alarm_service.h"
#include "ui_display.h"
#include "lcd.h"
#include "usart.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include <stdio.h>
#include <string.h>

#define BODY_Y       27
#define FOOTER_Y     214
#define ROW_COUNT    5U
#define REFRESH_MS   250U

typedef struct
{
    lv_obj_t *box;
    lv_obj_t *name;
    lv_obj_t *value;
    lv_obj_t *detail;
} UiRow_t;

static SensorData_t s_snap;
static uint32_t s_events;
static SemaphoreHandle_t s_mutex;
static uint8_t s_page = 0xFFU;
static TickType_t s_last_refresh;
static TickType_t s_last_panel_check;
static lv_obj_t *s_body;
static lv_obj_t *s_title;
static lv_obj_t *s_page_number;
static lv_obj_t *s_health;
static lv_obj_t *s_alarm;
static lv_obj_t *s_hint;
static UiRow_t s_rows[PARAM_NUM];

static lv_color_t color565(uint16_t value)
{
    return lv_color_make((uint8_t)((value >> 11) << 3),
                         (uint8_t)(((value >> 5) & 0x3FU) << 2),
                         (uint8_t)((value & 0x1FU) << 3));
}

static lv_obj_t *box(lv_obj_t *parent, int x, int y, int w, int h, uint16_t bg)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_size(obj, w, h);
    lv_obj_set_style_bg_color(obj, color565(bg), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    return obj;
}

static lv_obj_t *label(lv_obj_t *parent, int x, int y, int w, const lv_font_t *font)
{
    lv_obj_t *obj = lv_label_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_pos(obj, x, y);
    lv_label_set_long_mode(obj, LV_LABEL_LONG_CLIP);
    lv_obj_set_width(obj, w);
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, color565(UI_TEXT), 0);
    lv_label_set_text(obj, "");
    return obj;
}

static void text_set(lv_obj_t *obj, const char *text, uint16_t color)
{
    lv_color_t next = color565(color);
    if (strcmp(lv_label_get_text(obj), text) != 0) { lv_label_set_text(obj, text); }
    if (lv_obj_get_style_text_color(obj, 0).full != next.full)
    {
        lv_obj_set_style_text_color(obj, next, 0);
    }
}

void AppMonitor_BootStart(void)
{
    lv_obj_t *screen, *bar;
    UiDisplay_Init();
    screen = lv_scr_act();
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen, color565(UI_BG), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    bar = box(screen, 0, 0, LCD_WIDTH, 40, UI_TITLE_BG);
    text_set(label(bar, 12, 10, 298, &UiFont_Text), "智能环境监测与安全联动系统", UI_TEXT);
    text_set(label(screen, 12, 50, 298, &UiFont_Text), BOARD_NAME, UI_ACCENT);
    text_set(label(screen, 12, 74, 298, &UiFont_Text), "正在自检...", UI_TEXT_DIM);
    UiDisplay_RefreshNow();
}

void AppMonitor_BootLine(const char *line, uint8_t step, uint16_t color)
{
    text_set(label(lv_scr_act(), 20, 80 + step * 19, 286, &UiFont_Text), line, color);
    UiDisplay_RefreshNow();
}

void AppMonitor_Init(void)
{
    memset(&s_snap, 0, sizeof(s_snap));
    s_snap.temperature = TEMP_INVALID;
    s_snap.humidity = HUMIDITY_INVALID;
    s_events = 0U;
    s_mutex = xSemaphoreCreateMutex();
    configASSERT(s_mutex != NULL);
}

void AppMonitor_Publish(const SensorData_t *data, uint32_t events)
{
    if (data == NULL || xSemaphoreTake(s_mutex, pdMS_TO_TICKS(20)) != pdTRUE) { return; }
    s_snap = *data;
    s_events = events;
    xSemaphoreGive(s_mutex);
}

uint8_t AppMonitor_GetSnapshot(SensorData_t *data, uint32_t *events)
{
    if (data == NULL || xSemaphoreTake(s_mutex, pdMS_TO_TICKS(20)) != pdTRUE) { return 0U; }
    *data = s_snap;
    if (events != NULL) { *events = s_events; }
    xSemaphoreGive(s_mutex);
    return 1U;
}

static void build_shell(void)
{
    lv_obj_t *screen = lv_scr_act();
    lv_obj_t *head, *foot;
    lv_obj_clean(screen);
    head = box(screen, 0, 0, LCD_WIDTH, BODY_Y, UI_TITLE_BG);
    s_title = label(head, 8, 5, 120, &UiFont_Text);
    s_page_number = label(head, 136, 5, 40, &UiFont_Text);
    text_set(label(head, 192, 5, 116, &UiFont_Text), "1< Page >3", UI_TEXT_DIM);
    s_body = box(screen, 0, BODY_Y, LCD_WIDTH, FOOTER_Y - BODY_Y, UI_BG);
    foot = box(screen, 0, FOOTER_Y, LCD_WIDTH, LCD_HEIGHT - FOOTER_Y, UI_PANEL);
    s_health = label(foot, 8, 5, 40, &UiFont_Text);
    s_alarm = label(foot, 56, 5, 100, &UiFont_Text);
    s_hint = label(foot, 160, 5, 156, &UiFont_Text);
}

static void make_row(UiRow_t *row, int x, int y, int w, int h, uint8_t card)
{
    row->box = box(s_body, x, y, w, h, UI_PANEL);
    row->name = label(row->box, 8, 4, card ? w - 16 : 144, &UiFont_Text);
    row->value = label(row->box, card ? 8 : 154, card ? 23 : 4,
                       card ? w - 16 : w - 161, card ? &UiFont_Number : &UiFont_Text);
    row->detail = card ? label(row->box, 8, 63, w - 16, &UiFont_Text) : NULL;
}

static void build_page(uint8_t page)
{
    static const char *const titles[] = { "环境监测", "传感器诊断", "参数设置", "手动控制" };
    uint8_t i, count;
    char pg[8];

    lv_obj_clean(s_body);
    if (page == UI_PAGE_MAIN)
    {
        for (i = 0; i < 4U; ++i)
        {
            make_row(&s_rows[i], 6 + (i % 2U) * 158, 5 + (i / 2U) * 91, 150, 85, 1U);
        }
    }
    else
    {
        count = page == UI_PAGE_MANUAL ? MANUAL_ITEM_NUM :
                (page == UI_PAGE_PARAM ? PARAM_NUM : ROW_COUNT);
        for (i = 0; i < count; ++i)
        {
            make_row(&s_rows[i], 6, 3 + i * 26, 308, 24, 0U);
        }
    }
    text_set(s_title, titles[page], UI_TEXT);
    snprintf(pg, sizeof(pg), "%u/%u", (unsigned)(page + 1U), (unsigned)UI_PAGE_NUM);
    text_set(s_page_number, pg, UI_ACCENT);
    s_page = page;
}

static void update_row(uint8_t i, const char *name, const char *value, uint16_t color, uint8_t selected)
{
    UiRow_t *row = &s_rows[i];
    lv_color_t background = color565(selected ? UI_TITLE_BG : UI_PANEL);
    if (lv_obj_get_style_bg_color(row->box, 0).full != background.full)
    {
        lv_obj_set_style_bg_color(row->box, background, 0);
    }
    text_set(row->name, name, selected ? UI_ACCENT : UI_TEXT_DIM);
    text_set(row->value, value, color);
}

static const char *temperature_status(const SensorData_t *s)
{
    return (s->error & SENSOR_ERR_TEMP) ? "数据无效" : "待测";
}

static void update_dash(const SensorData_t *s, uint32_t events, const SystemParam_t *params)
{
    char value[18], detail[24];
    if (s->analog_valid & ANALOG_ENABLE_SMOKE)
    {
        snprintf(value, sizeof(value), "%u%%", (unsigned)Sensor_SmokePercent(s->mq2_adc));
        snprintf(detail, sizeof(detail), "阈值 %u%%", (unsigned)Sensor_SmokePercent(params->smoke_on));
    }
    else { strcpy(value, "--"); strcpy(detail, "数据无效"); }
    update_row(0, "烟雾", value, (events & EVENT_SMOKE) ? UI_ALARM : UI_TEXT, 0);
    text_set(s_rows[0].detail, detail, UI_TEXT_DIM);

    if (s->temperature != TEMP_INVALID)
    {
        snprintf(value, sizeof(value), "%.1f", s->temperature);
        snprintf(detail, sizeof(detail), "℃ / 阈值 %.0f", params->temp_on);
    }
    else { strcpy(value, "--"); strcpy(detail, temperature_status(s)); }
    update_row(1, "温度", value, (events & EVENT_TEMP) ? UI_ALARM : UI_TEXT, 0);
    text_set(s_rows[1].detail, detail, UI_TEXT_DIM);

    if (s->analog_valid & ANALOG_ENABLE_LIGHT)
    {
        snprintf(value, sizeof(value), "%u%%", (unsigned)s->light_pct);
        snprintf(detail, sizeof(detail), "ADC %u", (unsigned)s->light_adc);
    }
    else { strcpy(value, "--"); strcpy(detail, "数据无效"); }
    update_row(2, "光照", value, UI_TEXT, 0);
    text_set(s_rows[2].detail, detail, UI_TEXT_DIM);

    if (s->humidity >= 0.0f) { snprintf(value, sizeof(value), "%.1f%%", s->humidity); }
    else { strcpy(value, "--"); }
    update_row(3, "湿度", value, UI_TEXT, 0);
    text_set(s_rows[3].detail, s->humidity >= 0.0f ? "RH" : temperature_status(s), UI_TEXT_DIM);


}

static void update_sensor(const SensorData_t *s, uint8_t latched)
{
    const char *smoke = (s->analog_valid & ANALOG_ENABLE_SMOKE) ? "采样正常" : "数据无效";
    const char *light = (s->analog_valid & ANALOG_ENABLE_LIGHT) ? "采样正常" : "数据无效";
    update_row(0, "烟雾 MQ-2", smoke, (s->error & SENSOR_ERR_MQ2) ? UI_ALARM : UI_TEXT, 0);
    update_row(1, "温湿度 DHT11", s->temperature != TEMP_INVALID ? "采样正常" : temperature_status(s),
               (s->error & SENSOR_ERR_TEMP) ? UI_ALARM : UI_TEXT, 0);
    update_row(2, "光照", light, (s->error & SENSOR_ERR_LIGHT) ? UI_ALARM : UI_TEXT, 0);
    update_row(3, "EEPROM", AppConfig_EepromReady() ? "在线" : "未检测到",
               AppConfig_EepromReady() ? UI_OK : UI_WARN, 0);
    update_row(4, "报警锁存", latched ? "是" : "否", latched ? UI_WARN : UI_TEXT, 0);
}

static void update_params(const UiState_t *ui)
{
    uint8_t index;
    for (index = 0; index < PARAM_NUM; ++index)
    {
        uint8_t selected = index == ui->cursor;
        uint8_t editing = selected && ui->editing;
        char value[16];
        AppConfig_FormatParam(index, editing ? ui->edit_value : AppConfig_GetParam(index),
                              value, sizeof(value));
        update_row(index, AppConfig_ParamName(index), value, editing ? UI_WARN : UI_TEXT, selected);
    }
}

static void update_manual(const UiState_t *ui, const SystemParam_t *p)
{
    const char *fan = p->manual_fan ?
        (AppConfig_FanDirection(p) > 0 ? "手动正转" : "手动反转") :
        (AppConfig_FanDirection(p) > 0 ? "自动正转" : "自动反转");
    update_row(0, "排风", fan, UI_TEXT, ui->cursor == MANUAL_ITEM_FAN);
    update_row(1, "蜂鸣", p->manual_buzzer ? "手动开" : "报警联动", UI_TEXT, ui->cursor == MANUAL_ITEM_BUZZER);
    update_row(2, "照明", p->manual_light ? "手动开" : "光照联动", UI_TEXT, ui->cursor == MANUAL_ITEM_LIGHT);
}

static void update_footer(const UiState_t *ui, uint32_t events, uint16_t error)
{
    const char *hint = "#Ack";
    char alarm[20];
    text_set(s_health, error ? "故障" : "监测", error ? UI_ALARM : UI_TEXT_DIM);
    if (events & EVENT_ALL_ALARM)
    {
        snprintf(alarm, sizeof(alarm), "报警:%s", AlarmService_Name(events));
        text_set(s_alarm, alarm, (events & (EVENT_SMOKE | EVENT_TEMP)) ? UI_ALARM : UI_WARN);
    }
    else { text_set(s_alarm, "正常", UI_OK); }

    if (ui->editing) { hint = "2+ 8- #Save *Cancel"; }
    else if (ui->page == UI_PAGE_PARAM) { hint = "2/8 #Edit *Home"; }
    else if (ui->page == UI_PAGE_MANUAL) { hint = "2/8 #Apply *Home"; }
    else if (ui->page != UI_PAGE_MAIN) { hint = "*Home"; }
    text_set(s_hint, ui->toast_ms ? ui->toast : hint, ui->toast_ms ? UI_WARN : UI_TEXT_DIM);
}

void AppMonitor_Render(void)
{
    UiState_t *shared = AppMenu_GetUi();
    UiState_t ui;
    SensorData_t data;
    SystemParam_t params;
    uint32_t events;
    uint8_t latched;
    TickType_t now = xTaskGetTickCount();

    if ((TickType_t)(now - s_last_panel_check) >= pdMS_TO_TICKS(2000))
    {
        s_last_panel_check = now;
        if (LCD_RecoverIfNeeded())
        {
            lv_obj_invalidate(lv_scr_act());
            LOG("LCD: panel status lost, reinitialized");
        }
    }

    taskENTER_CRITICAL();
    ui = *shared;
    shared->dirty = 0U;
    params = *AppConfig_Get();
    latched = AlarmService_GetState()->latched_mask != 0U;
    taskEXIT_CRITICAL();

    if (ui.dirty || s_page != ui.page || (TickType_t)(now - s_last_refresh) >= pdMS_TO_TICKS(REFRESH_MS))
    {
        if (AppMonitor_GetSnapshot(&data, &events))
        {
            s_last_refresh = now;
            if (s_body == NULL) { build_shell(); }
            if (s_page != ui.page) { build_page(ui.page); }
            switch (ui.page)
            {
                case UI_PAGE_MAIN:   update_dash(&data, events, &params); break;
                case UI_PAGE_SENSOR: update_sensor(&data, latched); break;
                case UI_PAGE_PARAM:  update_params(&ui); break;
                case UI_PAGE_MANUAL: update_manual(&ui, &params); break;
                default: break;
            }
            update_footer(&ui, events, data.error);
        }
        else if (ui.dirty) { AppMonitor_RequestRedraw(); }
    }
    UiDisplay_Pump();
}

void AppMonitor_RequestRedraw(void)
{
    AppMenu_GetUi()->dirty = 1U;
}
