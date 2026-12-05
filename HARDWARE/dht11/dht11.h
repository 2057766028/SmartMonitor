#ifndef DHT11_H
#define DHT11_H

#include <stdint.h>

typedef enum
{
    DHT11_OK,
    DHT11_NO_RESPONSE,
    DHT11_BAD_FRAME
} DHT11_Result_t;

void DHT11_Init(void);
DHT11_Result_t DHT11_Read(float *temperature, float *humidity);
DHT11_Result_t DHT11_Decode(const uint8_t frame[5], float *temperature, float *humidity);

#endif
