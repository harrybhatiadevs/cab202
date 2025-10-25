#ifndef LFSR_H
#define LFSR_H

#include <stdint.h>

typedef struct
{
    uint32_t state;
} lfsr_t;

void lfsr_seed(lfsr_t *lfsr, uint32_t seed);
uint8_t lfsr_next_step(lfsr_t *lfsr);
uint32_t lfsr_get_state(const lfsr_t *lfsr);
void lfsr_set_state(lfsr_t *lfsr, uint32_t state);

#endif
