#ifndef KEYPAD_STATE_H
#define KEYPAD_STATE_H

#include <stdint.h>

typedef struct
{
    uint16_t candidate;
    uint8_t stable_count;
    uint8_t wait_release;
} KeypadState_t;

static inline char Keypad_Update(KeypadState_t *state, uint16_t mask)
{
    static const char keys[16] = "123A456B789C*0#D";
    uint8_t index = 0U;

    /* Ghosted or simultaneous keys require a full release before accepting another key. */
    if ((mask & (uint16_t)(mask - 1U)) != 0U) { state->wait_release = 1U; }

    if (mask != state->candidate)
    {
        state->candidate = mask;
        state->stable_count = 1U;
        return 0;
    }
    if (state->stable_count < 3U) { ++state->stable_count; }
    if (state->stable_count < 3U) { return 0; }
    if (mask == 0U)
    {
        state->wait_release = 0U;
        return 0;
    }
    if (state->wait_release) { return 0; }

    state->wait_release = 1U;
    while ((mask & 1U) == 0U) { mask >>= 1; ++index; }
    return keys[index];
}

#endif
