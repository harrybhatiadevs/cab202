#ifndef UI_H
#define UI_H

#include <stdint.h>

void ui_init(void);
void ui_show_step(uint8_t step);
void ui_show_success(void);
void ui_show_fail(void);
void ui_show_score(uint16_t score);
void ui_clear(void);

#endif
