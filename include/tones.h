#ifndef TONES_H
#define TONES_H

#include <stdint.h>

typedef enum
{
    TONE_STEP_S1 = 0,
    TONE_STEP_S2 = 1,
    TONE_STEP_S3 = 2,
    TONE_STEP_S4 = 3
} tone_step_t;

void tones_init(uint8_t xy_digits);
void tones_reset_octave(void);
void tones_increase_octave(void);
void tones_decrease_octave(void);
uint16_t tones_frequency_for_step(uint8_t step);
uint16_t tones_base_frequency(uint8_t step);

#endif
