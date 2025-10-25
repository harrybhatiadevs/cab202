#include "ui.h"
#include "hal/display.h"
#include "display_macros.h"

#include <stdbool.h>

static const uint8_t DIGIT_PATTERNS[10] = {
    DISP_SEG_A & DISP_SEG_B & DISP_SEG_C & DISP_SEG_D & DISP_SEG_E & DISP_SEG_F,                               // 0
    DISP_SEG_B & DISP_SEG_C,                                                                                     // 1
    DISP_SEG_A & DISP_SEG_B & DISP_SEG_D & DISP_SEG_E & DISP_SEG_G,                                              // 2
    DISP_SEG_A & DISP_SEG_B & DISP_SEG_C & DISP_SEG_D & DISP_SEG_G,                                              // 3
    DISP_SEG_B & DISP_SEG_C & DISP_SEG_F & DISP_SEG_G,                                                           // 4
    DISP_SEG_A & DISP_SEG_C & DISP_SEG_D & DISP_SEG_F & DISP_SEG_G,                                              // 5
    DISP_SEG_A & DISP_SEG_C & DISP_SEG_D & DISP_SEG_E & DISP_SEG_F & DISP_SEG_G,                                 // 6
    DISP_SEG_A & DISP_SEG_B & DISP_SEG_C,                                                                        // 7
    DISP_ON,                                                                                                     // 8
    DISP_SEG_A & DISP_SEG_B & DISP_SEG_C & DISP_SEG_D & DISP_SEG_F & DISP_SEG_G                                  // 9
};

void ui_init(void)
{
    hal_display_init();
    ui_clear();
}

void ui_show_step(uint8_t step)
{
    uint8_t left = DISP_OFF | DISP_LHS;
    uint8_t right = DISP_OFF;

    switch (step & 0x03U)
    {
    case 0U:
        left = (DISP_SEG_E & DISP_SEG_F) | DISP_LHS;
        right = DISP_OFF;
        break;
    case 1U:
        left = (DISP_SEG_B & DISP_SEG_C) | DISP_LHS;
        right = DISP_OFF;
        break;
    case 2U:
        left = DISP_OFF | DISP_LHS;
        right = DISP_SEG_E & DISP_SEG_F;
        break;
    default:
        left = DISP_OFF | DISP_LHS;
        right = DISP_SEG_B & DISP_SEG_C;
        break;
    }

    hal_display_set_raw(left, right);
}

void ui_show_success(void)
{
    hal_display_set_raw(DISP_ON | DISP_LHS, DISP_ON);
}

void ui_show_fail(void)
{
    uint8_t pattern = DISP_SEG_G;
    hal_display_set_raw(pattern | DISP_LHS, pattern);
}

void ui_show_score(uint16_t score)
{
    uint16_t value = score;
    while (value >= 100U)
    {
        value -= 100U;
    }

    uint8_t tens = 0U;
    while (value >= 10U)
    {
        value -= 10U;
        tens += 1U;
    }

    uint8_t ones = (uint8_t)value;
    bool show_leading_zero = score > 99U;

    uint8_t left = DISP_OFF | DISP_LHS;
    if (tens > 0U || show_leading_zero)
    {
        left = DIGIT_PATTERNS[tens] | DISP_LHS;
    }

    uint8_t right = DIGIT_PATTERNS[ones];
    hal_display_set_raw(left, right);
}

void ui_clear(void)
{
    hal_display_set_raw(DISP_OFF | DISP_LHS, DISP_OFF);
}
