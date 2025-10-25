#include "hal/adc.h"

#include <avr/io.h>

void hal_adc_init(void)
{
    PORTA.DIRCLR = PIN2_bm;

    VREF.ADC0REF = VREF_REFSEL_VDD_gc;

    ADC0.CTRLA = 0;
    ADC0.CTRLC = ADC_SAMPCAP_bm | ADC_PRESC_DIV32_gc;
    ADC0.CTRLD = 0;
    ADC0.MUXPOS = ADC_MUXPOS_AIN2_gc;
    ADC0.CTRLA = ADC_ENABLE_bm;
}

uint16_t hal_adc_read(void)
{
    ADC0.COMMAND = ADC_STCONV_bm;
    while ((ADC0.INTFLAGS & ADC_RESRDY_bm) == 0U)
    {
    }
    uint16_t result = ADC0.RES;
    ADC0.INTFLAGS = ADC_RESRDY_bm;
    return result;
}
