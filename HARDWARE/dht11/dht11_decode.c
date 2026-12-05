#include "dht11.h"

DHT11_Result_t DHT11_Decode(const uint8_t frame[5], float *temperature, float *humidity)
{
    uint8_t rh_fraction = frame[1];
    uint8_t t_fraction = frame[3] & 0x7FU;
    uint16_t rh = (uint16_t)(frame[0] * 10U + rh_fraction);
    int16_t t = (int16_t)(frame[2] * 10U + t_fraction);
    if (frame[3] & 0x80U) { t = (int16_t)-t; }
    if ((uint8_t)(frame[0] + frame[1] + frame[2] + frame[3]) != frame[4] ||
        rh_fraction > 9U || t_fraction > 9U || rh > 1000U || t < -200 || t > 600)
    {
        return DHT11_BAD_FRAME;
    }
    *temperature = (float)t / 10.0f;
    *humidity = (float)rh / 10.0f;
    return DHT11_OK;
}
