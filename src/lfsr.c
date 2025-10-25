#include "lfsr.h"

#define LFSR_MASK 0xE2025CABUL

void lfsr_seed(lfsr_t *lfsr, uint32_t seed)
{
    if (seed == 0U)
    {
        seed = LFSR_MASK;
    }
    lfsr->state = seed;
}

uint8_t lfsr_next_step(lfsr_t *lfsr)
{
    uint32_t bit = lfsr->state & 1UL;
    lfsr->state >>= 1;
    if (bit == 1UL)
    {
        lfsr->state ^= LFSR_MASK;
    }
    return (uint8_t)(lfsr->state & 0x03U);
}

uint32_t lfsr_get_state(const lfsr_t *lfsr)
{
    return lfsr->state;
}

void lfsr_set_state(lfsr_t *lfsr, uint32_t state)
{
    if (state == 0U)
    {
        state = LFSR_MASK;
    }
    lfsr->state = state;
}
