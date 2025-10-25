#ifndef UART_H
#define UART_H

#include <stdbool.h>
#include <stdint.h>

#include "highscore.h"

typedef enum
{
    UART_EVENT_STEP,
    UART_EVENT_INC_FREQ,
    UART_EVENT_DEC_FREQ,
    UART_EVENT_RESET,
    UART_EVENT_SEED_READY,
    UART_EVENT_NAME_COMPLETE
} uart_event_type_t;

typedef struct
{
    uart_event_type_t type;
    union
    {
        uint8_t step;
        uint32_t seed;
        struct
        {
            char name[HIGHSCORE_NAME_LIMIT];
            uint8_t length;
        } name;
    } data;
} uart_event_t;

void uart_init(void);
void uart_service(void);
bool uart_pop_event(uart_event_t *event);
void uart_start_name_prompt(void);
bool uart_name_in_progress(void);
void uart_write_string(const char *text);
void uart_write_score(uint16_t score);

#endif
