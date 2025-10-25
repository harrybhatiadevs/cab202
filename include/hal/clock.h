#ifndef HAL_CLOCK_H
#define HAL_CLOCK_H

#include <stdbool.h>
#include <stdint.h>

void hal_clock_init(void);
uint32_t hal_clock_millis(void);
bool hal_clock_expired(uint32_t start_ms, uint16_t duration_ms);

#endif
