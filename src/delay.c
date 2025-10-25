#include "delay.h"
#include "hal/adc.h"

void delay_init(void)
{
    hal_adc_init();
}

uint16_t delay_current_ms(void)
{
    uint16_t sample = hal_adc_read();
    uint32_t scaled = (uint32_t)sample * 1750UL;
    scaled += 512UL;
    scaled >>= 10;
    return (uint16_t)(250U + (uint16_t)scaled);
}
