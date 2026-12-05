/**
  ******************************************************************************
  * @file    tasks.c
  * @brief   五个任务的创建与实现
  *
  *  任务          优先级  周期      职责
  *  SensorTask      3    50ms      采集 + 发布快照（队列满则丢弃最旧数据）
  *  AlarmTask       4    事件驱动   阈值判定 + 事件组 + 报警等级
  *  ControlTask     3    100ms     执行器联动（唯一控制点）
  *  KeyTask         2    10ms      4×4 矩阵键盘 + 菜单交互
  *  DisplayTask     1    40ms      TFT 界面刷新
  ******************************************************************************
  */

#include "tasks.h"
#include "app_config.h"
#include "app_monitor.h"
#include "app_menu.h"
#include "app_alarm.h"
#include "app_control.h"
#include "sensor_service.h"
#include "alarm_service.h"
#include "keypad.h"
#include "usart.h"
#include "board_config.h"

QueueHandle_t      g_sensor_queue = NULL;
EventGroupHandle_t g_event_group  = NULL;

static TaskHandle_t s_task_sensor  = NULL;
static TaskHandle_t s_task_alarm   = NULL;
static TaskHandle_t s_task_control = NULL;
static TaskHandle_t s_task_key     = NULL;
static TaskHandle_t s_task_display = NULL;

static volatile uint32_t s_drop_count = 0;   /* 队列满丢弃计数（诊断用） */

/*------------------------------------------------------------------------------
 * 采集任务
 *----------------------------------------------------------------------------*/
static void SensorTask(void *pvParameters)
{
    SensorData_t data = { 0 };

    (void)pvParameters;
    data.temperature = TEMP_INVALID;
    data.humidity = HUMIDITY_INVALID;
    SensorService_Init();

    for (;;)
    {
        SensorService_Update(&data);

        if (xQueueSend(g_sensor_queue, &data, 0) != pdTRUE)
        {
            /* 队列满：丢弃本次数据并计数，绝不无界阻塞采集任务 */
            SensorData_t discard;
            (void)xQueueReceive(g_sensor_queue, &discard, 0);
            (void)xQueueSend(g_sensor_queue, &data, 0);
            s_drop_count++;
        }

        vTaskDelay(pdMS_TO_TICKS(SENSOR_PERIOD_MS));
    }
}

/*------------------------------------------------------------------------------
 * 报警任务
 *----------------------------------------------------------------------------*/
static void AlarmTask(void *pvParameters)
{
    SensorData_t data;
    uint32_t     mask;

    (void)pvParameters;
    AlarmService_Init();

    for (;;)
    {
        if (xQueueReceive(g_sensor_queue, &data, portMAX_DELAY) == pdTRUE)
        {
            mask = AlarmService_Evaluate(&data);

            /* 事件组表示"当前事件状态"，每次全量刷新 */
            (void)xEventGroupClearBits(g_event_group, EVENT_ALL_ALARM | EVENT_SENSOR_ERR);
            (void)xEventGroupSetBits(g_event_group, mask);

            AppMonitor_Publish(&data, mask);
        }
    }
}

/*------------------------------------------------------------------------------
 * 控制任务
 *----------------------------------------------------------------------------*/
static void ControlTask(void *pvParameters)
{
    SensorData_t data;
    TickType_t   last = xTaskGetTickCount();
    uint32_t     mask;
    uint8_t      have_data;

    (void)pvParameters;
    AppControl_Init();

    for (;;)
    {
        mask = xEventGroupGetBits(g_event_group);
        have_data = AppMonitor_GetSnapshot(&data, NULL);
        AppAlarm_Update(mask);
        AppAlarm_Tick((uint16_t)CONTROL_PERIOD_MS);
        AppControl_Apply(have_data ? &data : NULL, mask);

        vTaskDelayUntil(&last, pdMS_TO_TICKS(CONTROL_PERIOD_MS));
    }
}

/*------------------------------------------------------------------------------
 * 按键任务
 *----------------------------------------------------------------------------*/
static void KeyTask(void *pvParameters)
{
    char key;
    TickType_t  last = xTaskGetTickCount();

    (void)pvParameters;
    Keypad_Init();

    for (;;)
    {
        key = Keypad_Scan();
        if (key != 0) { AppMenu_Handle(key); }
        vTaskDelayUntil(&last, pdMS_TO_TICKS(KEY_PERIOD_MS));
    }
}

/*------------------------------------------------------------------------------
 * 显示任务
 *----------------------------------------------------------------------------*/
static void DisplayTask(void *pvParameters)
{
    (void)pvParameters;

    for (;;)
    {
        taskENTER_CRITICAL();
        AppMenu_Tick((uint16_t)DISPLAY_PERIOD_MS);
        taskEXIT_CRITICAL();
        AppMonitor_Render();
        vTaskDelay(pdMS_TO_TICKS(DISPLAY_PERIOD_MS));
    }
}

/*------------------------------------------------------------------------------
 * 创建全部任务
 *----------------------------------------------------------------------------*/
void APP_TasksCreate(void)
{
    g_sensor_queue = xQueueCreate(2, sizeof(SensorData_t));
    g_event_group  = xEventGroupCreate();

    configASSERT(g_sensor_queue != NULL);
    configASSERT(g_event_group != NULL);

    xTaskCreate(SensorTask,  "Sensor",  STACK_SENSOR,  NULL, TASK_PRIO_SENSOR,  &s_task_sensor);
    xTaskCreate(AlarmTask,   "Alarm",   STACK_ALARM,   NULL, TASK_PRIO_ALARM,   &s_task_alarm);
    xTaskCreate(ControlTask, "Control", STACK_CONTROL, NULL, TASK_PRIO_CONTROL, &s_task_control);
    xTaskCreate(KeyTask,     "Key",     STACK_KEY,     NULL, TASK_PRIO_KEY,     &s_task_key);
    xTaskCreate(DisplayTask, "Display", STACK_DISPLAY, NULL, TASK_PRIO_DISPLAY, &s_task_display);

    LOG("tasks created, drop=%lu", (unsigned long)s_drop_count);
}
