#ifndef HAL_BUTTONS_H
#define HAL_BUTTONS_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    HAL_BUTTON_S1 = 0,
    HAL_BUTTON_S2 = 1,
    HAL_BUTTON_S3 = 2,
    HAL_BUTTON_S4 = 3
} hal_button_id_t;

typedef enum
{
    HAL_BUTTON_EVENT_PRESS,
    HAL_BUTTON_EVENT_RELEASE
} hal_button_event_type_t;

typedef struct
{
    hal_button_event_type_t type;
    hal_button_id_t button;
} hal_button_event_t;

void hal_buttons_init(void);
void hal_buttons_poll(void);
bool hal_buttons_pop(hal_button_event_t *event);
bool hal_button_is_pressed(hal_button_id_t button);

#endif
