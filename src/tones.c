#include "tones.h"

#include <stdbool.h>

#define Q16_E_HIGH 49097U
#define Q16_C_SHARP 41285U
#define Q16_E_LOW 24548U

static uint16_t s_base[4] = {0};
static int8_t s_octave_shift = 0;

static uint16_t q16_apply(uint16_t value, uint16_t factor)
{
    uint32_t product = (uint32_t)value * (uint32_t)factor;
    product += 0x8000UL;
    return (uint16_t)(product >> 16);
}

void tones_init(uint8_t xy_digits)
{
    uint16_t base = (uint16_t)(400U + (uint16_t)xy_digits);

    s_base[TONE_STEP_S3] = base;
    s_base[TONE_STEP_S1] = q16_apply(base, Q16_E_HIGH);
    s_base[TONE_STEP_S2] = q16_apply(base, Q16_C_SHARP);
    s_base[TONE_STEP_S4] = q16_apply(base, Q16_E_LOW);

    s_octave_shift = 0;
}

void tones_reset_octave(void)
{
    s_octave_shift = 0;
}

static bool fits_upper_bound(uint16_t frequency, int8_t shift)
{
    uint32_t value = frequency;
    if (shift > 0)
    {
        for (int8_t i = 0; i < shift; ++i)
        {
            value <<= 1;
            if (value > 20000UL)
            {
                return false;
            }
        }
        return value <= 20000UL;
    }

    return true;
}

void tones_increase_octave(void)
{
    if (s_octave_shift >= 6)
    {
        return;
    }

    for (uint8_t i = 0; i < 4U; ++i)
    {
        if (!fits_upper_bound(s_base[i], s_octave_shift + 1))
        {
            return;
        }
    }
    s_octave_shift += 1;
}

void tones_decrease_octave(void)
{
    if (s_octave_shift <= -6)
    {
        return;
    }
    s_octave_shift -= 1;
}

uint16_t tones_frequency_for_step(uint8_t step)
{
    if (step > 3U)
    {
        return 0U;
    }

    uint32_t frequency = s_base[step];
    if (s_octave_shift > 0)
    {
        for (int8_t i = 0; i < s_octave_shift; ++i)
        {
            frequency <<= 1;
            if (frequency > 20000UL)
            {
                frequency = 20000UL;
                break;
            }
        }
    }
    else if (s_octave_shift < 0)
    {
        for (int8_t i = 0; i < -s_octave_shift; ++i)
        {
            frequency >>= 1;
            if (frequency < 20UL)
            {
                frequency = 20UL;
                break;
            }
        }
    }

    if (frequency < 20UL)
    {
        frequency = 20UL;
    }
    if (frequency > 20000UL)
    {
        frequency = 20000UL;
    }
    return (uint16_t)frequency;
}

uint16_t tones_base_frequency(uint8_t step)
{
    if (step > 3U)
    {
        return 0U;
    }
    return s_base[step];
}
