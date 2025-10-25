#ifndef HAL_DISPLAY_H
#define HAL_DISPLAY_H

#include <stdint.h>

void hal_display_init(void);
void hal_display_set_raw(uint8_t left, uint8_t right);
void hal_display_write_digit(uint8_t digit_index, uint8_t pattern);

#endif
