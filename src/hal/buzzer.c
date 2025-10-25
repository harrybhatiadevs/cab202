#include "hal/buzzer.h"
#include "util_math.h"

#include <avr/io.h>

#ifndef F_CPU
#define F_CPU 3333333UL
#endif

void hal_buzzer_init(void)
{
    PORTA.DIRSET = PIN5_bm;
    PORTMUX.TCAROUTEA = PORTMUX_TCA0_PORTA_gc;

    TCA0.SINGLE.CTRLA = 0;
    TCA0.SINGLE.CTRLB = TCA_SINGLE_WGMODE_SINGLESLOPE_gc | TCA_SINGLE_CMP0EN_bm;
    TCA0.SINGLE.CTRLC = 0;
    TCA0.SINGLE.CTRLD = 0;
    TCA0.SINGLE.CTRLECLR = TCA_SINGLE_DIR_bm;
    TCA0.SINGLE.CTRLESET = 0;
    TCA0.SINGLE.PER = 0;
    TCA0.SINGLE.CMP0 = 0;
}

void hal_buzzer_start(uint16_t frequency_hz)
{
    if (frequency_hz == 0U)
    {
        hal_buzzer_stop();
        return;
    }

    uint32_t top = util_u32_div_round(F_CPU, frequency_hz);
    if (top > 0U)
    {
        top -= 1U;
    }

    TCA0.SINGLE.CTRLA = 0;
    TCA0.SINGLE.PER = (uint16_t)top;
    TCA0.SINGLE.CMP0 = (uint16_t)(top >> 1);
    TCA0.SINGLE.CNT = 0;
    TCA0.SINGLE.CTRLA = TCA_SINGLE_CLKSEL_DIV1_gc | TCA_SINGLE_ENABLE_bm;
}

void hal_buzzer_stop(void)
{
    TCA0.SINGLE.CTRLA &= (uint8_t)(~TCA_SINGLE_ENABLE_bm);
    PORTA.OUTCLR = PIN5_bm;
}
