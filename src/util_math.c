#include "util_math.h"

uint32_t util_u32_div(uint32_t numerator, uint16_t denominator)
{
    uint32_t quotient = 0;
    uint32_t remainder = 0;
    for (int8_t bit = 31; bit >= 0; --bit)
    {
        remainder = (remainder << 1) | ((numerator >> bit) & 1UL);
        if (remainder >= denominator)
        {
            remainder -= denominator;
            quotient |= (1UL << bit);
        }
    }
    return quotient;
}

uint32_t util_u32_div_round(uint32_t numerator, uint16_t denominator)
{
    uint32_t quotient = 0;
    uint32_t remainder = 0;
    for (int8_t bit = 31; bit >= 0; --bit)
    {
        remainder = (remainder << 1) | ((numerator >> bit) & 1UL);
        if (remainder >= denominator)
        {
            remainder -= denominator;
            quotient |= (1UL << bit);
        }
    }
    if ((remainder << 1) >= denominator)
    {
        quotient += 1U;
    }
    return quotient;
}
