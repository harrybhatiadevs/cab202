#ifndef HAL_BUZZER_H
#define HAL_BUZZER_H

#include <stdint.h>

void hal_buzzer_init(void);
void hal_buzzer_start(uint16_t frequency_hz);
void hal_buzzer_stop(void);

#endif
