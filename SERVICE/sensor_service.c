#include "sensor_service.h"
#include "filter_service.h"
#include "board_config.h"
#include "dht11.h"
#include "adc.h"
#include "light.h"
#include "usart.h"
#include "FreeRTOS.h"
#include "task.h"
#include <stddef.h>

#define ANALOG_PERIOD_MS 200U

static Filter_MovAvg_t s_mq2_filter, s_light_filter;
static TickType_t s_last_analog, s_last_dht;
static DHT11_Result_t s_dht_status;

void SensorService_Init(void)
{
    s_last_analog = xTaskGetTickCount() - pdMS_TO_TICKS(ANALOG_PERIOD_MS);
    s_last_dht = xTaskGetTickCount(); /* DHT11 上电稳定后再发送第一帧。 */
    s_dht_status = DHT11_NO_RESPONSE;
}

static uint8_t sample_analog(SensorData_t *out, uint8_t channel, uint8_t flag,
                             uint16_t error, Filter_MovAvg_t *filter, uint16_t *filtered)
{
    uint16_t raw;
    if (!ADCx_ReadAverageChecked(channel, 4U, &raw) || raw <= 4U || raw >= 4091U)
    {
        out->analog_valid &= (uint8_t)~flag;
        out->error |= error;
        return 0U;
    }
    if ((out->analog_valid & flag) == 0U) { Filter_MovAvgInit(filter, raw); }
    *filtered = Filter_MovAvgUpdate(filter, raw);
    out->analog_valid |= flag;
    out->error &= (uint16_t)~error;
    return 1U;
}

void SensorService_Update(SensorData_t *out)
{
    TickType_t now = xTaskGetTickCount();
    if (out == NULL) { return; }

    if ((TickType_t)(now - s_last_dht) >= pdMS_TO_TICKS(DHT11_INTERVAL_MS))
    {
        float temperature, humidity;
        DHT11_Result_t result;
        s_last_dht = now;
        result = DHT11_Read(&temperature, &humidity);
        out->temperature = result == DHT11_OK ? temperature : TEMP_INVALID;
        out->humidity = result == DHT11_OK ? humidity : HUMIDITY_INVALID;
        if (result == DHT11_BAD_FRAME) { out->error |= SENSOR_ERR_TEMP; }
        else { out->error &= (uint16_t)~SENSOR_ERR_TEMP; }
        if (result != s_dht_status)
        {
            if (result == DHT11_OK) { LOG("DHT11: %.1f C, %.1f %%RH", temperature, humidity); }
            else { LOG("DHT11: %s", result == DHT11_NO_RESPONSE ? "no response" : "bad frame"); }
            s_dht_status = result;
        }
    }

    if ((TickType_t)(now - s_last_analog) < pdMS_TO_TICKS(ANALOG_PERIOD_MS)) { return; }
    s_last_analog = now;
    (void)sample_analog(out, MQ2_ADC_CHANNEL, ANALOG_ENABLE_SMOKE, SENSOR_ERR_MQ2,
                        &s_mq2_filter, &out->mq2_adc);
    if (sample_analog(out, LDR_ADC_CHANNEL, ANALOG_ENABLE_LIGHT, SENSOR_ERR_LIGHT,
                      &s_light_filter, &out->light_adc))
    {
        out->light_pct = Light_PercentFromADC(out->light_adc);
    }
}

