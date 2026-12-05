#include "app_alarm.h"
#include "alarm_service.h"

#define BEEP_ON_MS    500U
#define BEEP_OFF_MS   300U
#define LED_BLINK_MS  100U

static uint8_t  s_active;
static uint8_t  s_start_pending;
static uint8_t  s_beep_state;
static uint8_t  s_led_state;
static uint16_t s_beep_timer;
static uint16_t s_led_timer;

void AppAlarm_Init(void)
{
    s_active = 0U;
    s_start_pending = 0U;
    s_beep_state = 0U;
    s_led_state = 0U;
    s_beep_timer = 0U;
    s_led_timer = 0U;
}

void AppAlarm_Update(uint32_t events)
{
    uint8_t active = (events & EVENT_ALL_ALARM) != 0U;
    if (s_active == active) { return; }
    s_active = active;
    s_beep_state = active;
    s_start_pending = active;
    s_led_state = active;
    s_beep_timer = 0U;
    s_led_timer = 0U;
}

void AppAlarm_Tick(uint16_t elapsed_ms)
{
    if (!s_active) { return; }
    if (s_start_pending) { s_start_pending = 0U; return; }

    s_beep_timer += elapsed_ms;
    if (s_beep_timer >= (s_beep_state ? BEEP_ON_MS : BEEP_OFF_MS))
    {
        s_beep_timer = 0U;
        s_beep_state = !s_beep_state;
    }

    s_led_timer += elapsed_ms;
    if (s_led_timer >= LED_BLINK_MS)
    {
        s_led_timer = 0U;
        s_led_state = !s_led_state;
    }
}

uint8_t AppAlarm_BuzzerOn(void) { return s_beep_state; }
uint8_t AppAlarm_LedOn(void) { return s_led_state; }
