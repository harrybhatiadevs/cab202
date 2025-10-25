#include "hal/buttons.h"
#include "hal/clock.h"

#include <avr/io.h>

#define BUTTON_COUNT 4U
#define DEBOUNCE_MS 20U
#define BUTTON_QUEUE_CAPACITY 8U

typedef struct
{
    uint8_t stable_level;
    uint8_t last_sample;
    uint32_t transition_ms;
} button_state_t;

static button_state_t s_buttons[BUTTON_COUNT];
static hal_button_event_t s_queue[BUTTON_QUEUE_CAPACITY];
static uint8_t s_head = 0;
static uint8_t s_tail = 0;

static void queue_push(hal_button_event_type_t type, hal_button_id_t button)
{
    uint8_t next_tail = (uint8_t)((s_tail + 1U) % BUTTON_QUEUE_CAPACITY);
    if (next_tail == s_head)
    {
        return;
    }
    s_queue[s_tail].type = type;
    s_queue[s_tail].button = button;
    s_tail = next_tail;
}

static uint8_t button_mask(hal_button_id_t button)
{
    switch (button)
    {
    case HAL_BUTTON_S1:
        return PIN3_bm;
    case HAL_BUTTON_S2:
        return PIN2_bm;
    case HAL_BUTTON_S3:
        return PIN1_bm;
    default:
        return PIN0_bm;
    }
}

void hal_buttons_init(void)
{
    PORTB.DIRCLR = PIN3_bm | PIN2_bm | PIN1_bm | PIN0_bm;

    PORTB.PIN3CTRL = PORT_PULLUPEN_bm;
    PORTB.PIN2CTRL = PORT_PULLUPEN_bm;
    PORTB.PIN1CTRL = PORT_PULLUPEN_bm;
    PORTB.PIN0CTRL = PORT_PULLUPEN_bm;

    for (uint8_t i = 0; i < BUTTON_COUNT; ++i)
    {
        s_buttons[i].stable_level = 1U;
        s_buttons[i].last_sample = 1U;
        s_buttons[i].transition_ms = 0U;
    }

    s_head = 0U;
    s_tail = 0U;
}

void hal_buttons_poll(void)
{
    uint8_t raw = PORTB.IN;
    uint32_t now = hal_clock_millis();

    for (uint8_t index = 0; index < BUTTON_COUNT; ++index)
    {
        uint8_t mask = button_mask((hal_button_id_t)index);
        uint8_t level = (raw & mask) ? 1U : 0U;

        if (level != s_buttons[index].last_sample)
        {
            s_buttons[index].last_sample = level;
            s_buttons[index].transition_ms = now;
            continue;
        }

        if (level != s_buttons[index].stable_level)
        {
            if ((uint32_t)(now - s_buttons[index].transition_ms) >= DEBOUNCE_MS)
            {
                s_buttons[index].stable_level = level;
                if (level == 0U)
                {
                    queue_push(HAL_BUTTON_EVENT_PRESS, (hal_button_id_t)index);
                }
                else
                {
                    queue_push(HAL_BUTTON_EVENT_RELEASE, (hal_button_id_t)index);
                }
            }
        }
    }
}

bool hal_buttons_pop(hal_button_event_t *event)
{
    if (s_head == s_tail)
    {
        return false;
    }
    *event = s_queue[s_head];
    s_head = (uint8_t)((s_head + 1U) % BUTTON_QUEUE_CAPACITY);
    return true;
}

bool hal_button_is_pressed(hal_button_id_t button)
{
    return s_buttons[(uint8_t)button].stable_level == 0U;
}
