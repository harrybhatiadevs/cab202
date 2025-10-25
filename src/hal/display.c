#include "hal/display.h"
#include "display_macros.h"
#include "util_math.h"

#include <avr/io.h>
#include <avr/interrupt.h>

#ifndef F_CPU
#define F_CPU 3333333UL
#endif

static volatile uint8_t s_left = DISP_OFF | DISP_LHS;
static volatile uint8_t s_right = DISP_OFF;
static volatile uint8_t s_phase = 0U;

static void spi_transfer(uint8_t value)
{
    SPI0.DATA = value;
    while ((SPI0.INTFLAGS & SPI_IF_bm) == 0U)
    {
    }
}

ISR(TCB1_INT_vect)
{
    if (s_phase == 0U)
    {
        spi_transfer(s_left);
        s_phase = 1U;
    }
    else
    {
        spi_transfer(s_right);
        s_phase = 0U;
    }

    PORTA.OUTCLR = PIN1_bm;
    PORTA.OUTSET = PIN1_bm;

    TCB1.INTFLAGS = TCB_CAPT_bm;
}

void hal_display_init(void)
{
    PORTMUX.SPIROUTEA = PORTMUX_SPI0_ALT1_gc;

    PORTA.DIRSET = PIN1_bm;
    PORTA.OUTSET = PIN1_bm;

    PORTC.DIRSET = PIN0_bm | PIN2_bm;

    SPI0.CTRLA = 0;
    SPI0.CTRLB = SPI_SSD_bm;
    SPI0.CTRLA = SPI_ENABLE_bm | SPI_MASTER_bm;

    s_left = DISP_OFF | DISP_LHS;
    s_right = DISP_OFF;
    s_phase = 0U;

    TCB1.CTRLA = 0;
    TCB1.CTRLB = TCB_CNTMODE_INT_gc;
    TCB1.CNT = 0;
    uint16_t cmp = (uint16_t)(util_u32_div_round(F_CPU, 2000U) - 1U);
    TCB1.CCMP = cmp;
    TCB1.INTCTRL = TCB_CAPT_bm;
    TCB1.CTRLA = TCB_ENABLE_bm | TCB_CLKSEL_DIV1_gc;
}

void hal_display_set_raw(uint8_t left, uint8_t right)
{
    s_left = left | DISP_LHS;
    s_right = right & ~DISP_LHS;
}

void hal_display_write_digit(uint8_t digit_index, uint8_t pattern)
{
    if (digit_index == 0U)
    {
        s_left = pattern | DISP_LHS;
    }
    else
    {
        s_right = pattern & ~DISP_LHS;
    }
}
