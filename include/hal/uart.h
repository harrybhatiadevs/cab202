#ifndef HAL_UART_H
#define HAL_UART_H

#include <stdbool.h>
#include <stdint.h>

void hal_uart_init(void);
bool hal_uart_read_byte(uint8_t *byte);
void hal_uart_write_byte(uint8_t byte);
void hal_uart_write_buffer(const uint8_t *data, uint8_t length);

#endif
