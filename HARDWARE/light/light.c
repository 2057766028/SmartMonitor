#include "light.h"

uint8_t Light_PercentFromADC(uint16_t raw)
{
    uint16_t level = raw > 4095U ? 4095U : raw;
#if LDR_ADC_BRIGHT_LOW
    level = (uint16_t)(4095U - level);
#endif
    return (uint8_t)(((uint32_t)level * 100U + 2047U) / 4095U);
}
