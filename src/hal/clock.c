#include "hal/clock.h"
#include "util_math.h"

#include <avr/interrupt.h>
#include <avr/io.h>

#ifndef F_CPU
#define F_CPU 3333333UL
#endif

static volatile uint32_t s_millis = 0;

ISR(TCB0_INT_vect)
{
    s_millis += 1U;
    TCB0.INTFLAGS = TCB_CAPT_bm;
}

void hal_clock_init(void)
{
    s_millis = 0;

    TCB0.CTRLA = 0;
    TCB0.CTRLB = TCB_CNTMODE_INT_gc;
    TCB0.CNT = 0;

    uint16_t cmp = (uint16_t)(util_u32_div_round(F_CPU, 1000U) - 1U);
    TCB0.CCMP = cmp;

    TCB0.INTCTRL = TCB_CAPT_bm;
    TCB0.CTRLA = TCB_ENABLE_bm | TCB_CLKSEL_DIV1_gc;
}

uint32_t hal_clock_millis(void)
{
    uint32_t snapshot;
    uint8_t sreg = SREG;
    cli();
    snapshot = s_millis;
    SREG = sreg;
    return snapshot;
}

bool hal_clock_expired(uint32_t start_ms, uint16_t duration_ms)
{
    uint32_t now = hal_clock_millis();
    return (uint32_t)(now - start_ms) >= duration_ms;
}
