#include "keypad.h"
#include "keypad_state.h"
#include "board_config.h"
#include "delay.h"

#define ROW_PINS (KEYPAD_R1_PIN | KEYPAD_R2_PIN | KEYPAD_R3_PIN | KEYPAD_R4_PIN)
#define COL_PINS (KEYPAD_C1_PIN | KEYPAD_C2_PIN | KEYPAD_C3_PIN)

static KeypadState_t s_state;

void Keypad_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_AHB1PeriphClockCmd(KEYPAD_GPIO_CLK, ENABLE);
    GPIO_SetBits(KEYPAD_ROW_PORT, ROW_PINS);
    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin = ROW_PINS;
    gpio.GPIO_Mode = GPIO_Mode_OUT;
    gpio.GPIO_OType = GPIO_OType_OD;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(KEYPAD_ROW_PORT, &gpio);

    gpio.GPIO_Pin = COL_PINS;
    gpio.GPIO_Mode = GPIO_Mode_IN;
    gpio.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(KEYPAD_C123_PORT, &gpio);
    gpio.GPIO_Pin = KEYPAD_C4_PIN;
    GPIO_Init(KEYPAD_C4_PORT, &gpio);

    s_state.candidate = 0U;
    s_state.stable_count = 0U;
    s_state.wait_release = 1U; /* 开机时先等按键全部松开。 */
}

char Keypad_Scan(void)
{
    static const uint16_t rows[4] = { KEYPAD_R1_PIN, KEYPAD_R2_PIN, KEYPAD_R3_PIN, KEYPAD_R4_PIN };
    static const uint16_t cols[3] = { KEYPAD_C1_PIN, KEYPAD_C2_PIN, KEYPAD_C3_PIN };
    uint8_t row, col;
    uint16_t mask = 0U;

    for (row = 0U; row < 4U; ++row)
    {
        uint16_t inputs;
        GPIO_ResetBits(KEYPAD_ROW_PORT, rows[row]);
        delay_us(30U);
        inputs = GPIO_ReadInputData(KEYPAD_C123_PORT);
        for (col = 0U; col < 3U; ++col)
        {
            if ((inputs & cols[col]) == 0U) { mask |= (uint16_t)(1U << (4U * row + col)); }
        }
        if (GPIO_ReadInputDataBit(KEYPAD_C4_PORT, KEYPAD_C4_PIN) == Bit_RESET)
        {
            mask |= (uint16_t)(1U << (4U * row + 3U));
        }
        GPIO_SetBits(KEYPAD_ROW_PORT, rows[row]);
    }
    return Keypad_Update(&s_state, mask);
}
