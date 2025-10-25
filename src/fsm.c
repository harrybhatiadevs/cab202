#include "fsm.h"

#include "config.h"
#include "delay.h"
#include "hal/buzzer.h"
#include "hal/buttons.h"
#include "hal/clock.h"
#include "hal/uart.h"
#include "highscore.h"
#include "lfsr.h"
#include "tones.h"
#include "uart.h"
#include "ui.h"

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    FSM_STATE_RESET,
    FSM_STATE_SIMON_TURN,
    FSM_STATE_USER_TURN,
    FSM_STATE_SUCCESS,
    FSM_STATE_FAIL,
    FSM_STATE_NAME_ENTRY
} fsm_state_t;

typedef struct
{
    uint32_t playback_state;
    uint16_t step_index;
    uint8_t current_step;
    uint16_t delay_ms;
    uint16_t on_duration;
    uint16_t off_duration;
    uint32_t phase_start_ms;
    bool phase_on;
    bool initialised;
} simon_context_t;

typedef struct
{
    uint32_t lfsr_state;
    uint16_t step_index;
    uint16_t delay_ms;
    uint16_t min_duration;
    uint8_t expected_step;
    bool expect_ready;
    bool playback_active;
    uint8_t active_step;
    hal_button_id_t active_button;
    bool active_from_uart;
    bool release_received;
    uint32_t playback_start_ms;
} user_context_t;

typedef struct
{
    uint8_t phase;
    uint32_t phase_start_ms;
    uint16_t delay_ms;
} fail_context_t;

typedef struct
{
    uint32_t start_ms;
    uint16_t delay_ms;
    bool armed;
} success_context_t;

typedef struct
{
    char name[HIGHSCORE_NAME_LIMIT];
    uint8_t length;
    bool available;
} name_result_t;

static fsm_state_t s_state = FSM_STATE_RESET;
static simon_context_t s_simon;
static user_context_t s_user;
static fail_context_t s_fail;
static success_context_t s_success;
static name_result_t s_name_result;

static lfsr_t s_lfsr;
static uint32_t s_anchor_state = 0U;
static uint32_t s_sequence_start_state = 0U;
static uint32_t s_sequence_end_state = 0U;
static uint16_t s_sequence_length = 1U;
static uint16_t s_last_score = 0U;

static uint32_t s_pending_seed = 0U;
static bool s_has_pending_seed = false;
static bool s_force_initial_seed = true;
static bool s_reset_pending = true;

static uint8_t s_uart_step_queue[4];
static uint8_t s_uart_step_head = 0U;
static uint8_t s_uart_step_tail = 0U;

static const uint32_t s_initial_seed = STUDENT_ID_HEX;

static void queue_uart_step(uint8_t step)
{
    uint8_t next_tail = (uint8_t)((s_uart_step_tail + 1U) % (uint8_t)sizeof(s_uart_step_queue));
    if (next_tail == s_uart_step_head)
    {
        return;
    }
    s_uart_step_queue[s_uart_step_tail] = step;
    s_uart_step_tail = next_tail;
}

static bool deque_uart_step(uint8_t *step)
{
    if (s_uart_step_head == s_uart_step_tail)
    {
        return false;
    }
    *step = s_uart_step_queue[s_uart_step_head];
    s_uart_step_head = (uint8_t)((s_uart_step_head + 1U) % (uint8_t)sizeof(s_uart_step_queue));
    return true;
}

static uint8_t button_to_step(hal_button_id_t button)
{
    switch (button)
    {
    case HAL_BUTTON_S1:
        return 0U;
    case HAL_BUTTON_S2:
        return 1U;
    case HAL_BUTTON_S3:
        return 2U;
    default:
        return 3U;
    }
}

static void update_active_frequency(void)
{
    if (s_state == FSM_STATE_SIMON_TURN && s_simon.phase_on)
    {
        uint16_t frequency = tones_frequency_for_step(s_simon.current_step & 0x03U);
        hal_buzzer_start(frequency);
        return;
    }

    if (s_state == FSM_STATE_USER_TURN && s_user.playback_active)
    {
        uint16_t frequency = tones_frequency_for_step(s_user.active_step & 0x03U);
        hal_buzzer_start(frequency);
    }
}

static void enter_reset_state(void)
{
    s_state = FSM_STATE_RESET;
    s_reset_pending = true;
    s_simon.initialised = false;
    s_user.playback_active = false;
    s_uart_step_head = 0U;
    s_uart_step_tail = 0U;
    hal_buzzer_stop();
    ui_clear();
}

static void begin_simon_step(void)
{
    lfsr_t temp = {s_simon.playback_state};
    uint8_t step = lfsr_next_step(&temp);
    s_simon.playback_state = lfsr_get_state(&temp);
    s_simon.current_step = step;

    s_simon.delay_ms = delay_current_ms();
    s_simon.on_duration = s_simon.delay_ms >> 1;
    s_simon.off_duration = (uint16_t)(s_simon.delay_ms - s_simon.on_duration);

    if (s_simon.on_duration == 0U)
    {
        s_simon.on_duration = 1U;
    }
    if (s_simon.off_duration == 0U)
    {
        s_simon.off_duration = 1U;
    }

    s_simon.phase_start_ms = hal_clock_millis();
    s_simon.phase_on = true;

    ui_show_step(step);
    hal_buzzer_start(tones_frequency_for_step(step));
}

static void handle_simon_state(void)
{
    if (!s_simon.initialised)
    {
        s_simon.playback_state = s_sequence_start_state;
        s_simon.step_index = 0U;
        s_simon.phase_on = false;
        s_simon.initialised = true;
        begin_simon_step();
        return;
    }

    if (s_simon.phase_on)
    {
        if (hal_clock_expired(s_simon.phase_start_ms, s_simon.on_duration))
        {
            hal_buzzer_stop();
            ui_clear();
            s_simon.phase_on = false;
            s_simon.phase_start_ms = hal_clock_millis();
        }
        return;
    }

    if (!hal_clock_expired(s_simon.phase_start_ms, s_simon.off_duration))
    {
        return;
    }

    s_simon.step_index += 1U;
    if (s_simon.step_index >= s_sequence_length)
    {
        s_sequence_end_state = s_simon.playback_state;
        s_user.expect_ready = false;
        s_user.playback_active = false;
        s_user.step_index = 0U;
        s_user.lfsr_state = s_sequence_start_state;
        s_state = FSM_STATE_USER_TURN;
        return;
    }

    begin_simon_step();
}

static void user_prepare_next(void)
{
    if (s_user.expect_ready || s_user.step_index >= s_sequence_length)
    {
        return;
    }

    lfsr_t temp = {s_user.lfsr_state};
    uint8_t step = lfsr_next_step(&temp);
    s_user.lfsr_state = lfsr_get_state(&temp);
    s_user.expected_step = step;
    s_user.delay_ms = delay_current_ms();
    s_user.min_duration = s_user.delay_ms >> 1;
    if (s_user.min_duration == 0U)
    {
        s_user.min_duration = 1U;
    }
    s_user.expect_ready = true;
}

static void user_start_playback(uint8_t step, bool from_uart, hal_button_id_t button)
{
    s_user.playback_active = true;
    s_user.active_step = step;
    s_user.active_button = button;
    s_user.active_from_uart = from_uart;
    s_user.release_received = from_uart;
    s_user.playback_start_ms = hal_clock_millis();

    ui_show_step(step);
    hal_buzzer_start(tones_frequency_for_step(step));
    s_user.expect_ready = false;
}

static void transition_to_fail(void)
{
    s_last_score = s_sequence_length;
    s_fail.phase = 0U;
    s_fail.phase_start_ms = hal_clock_millis();
    s_fail.delay_ms = s_user.delay_ms;
    if (s_fail.delay_ms == 0U)
    {
        s_fail.delay_ms = 250U;
    }

    hal_buzzer_stop();
    ui_show_fail();

    uart_write_string("GAME OVER\n");
    uart_write_score(s_last_score);

    s_state = FSM_STATE_FAIL;
}

static void conclude_user_step(void)
{
    hal_buzzer_stop();
    ui_clear();

    s_user.playback_active = false;
    s_user.release_received = false;
    s_user.step_index += 1U;

    if (s_user.step_index >= s_sequence_length)
    {
        s_last_score = s_sequence_length;
        s_success.delay_ms = s_user.delay_ms;
        if (s_success.delay_ms == 0U)
        {
            s_success.delay_ms = 250U;
        }
        s_success.start_ms = hal_clock_millis();
        s_success.armed = true;

        uart_write_string("SUCCESS\n");
        uart_write_score(s_last_score);

        ui_show_success();
        s_state = FSM_STATE_SUCCESS;
        return;
    }

    user_prepare_next();
}

static void handle_button_press(hal_button_id_t button)
{
    if (s_state != FSM_STATE_USER_TURN)
    {
        return;
    }

    if (!s_user.expect_ready || s_user.playback_active)
    {
        return;
    }

    uint8_t step = button_to_step(button);
    if (step != (s_user.expected_step & 0x03U))
    {
        transition_to_fail();
        return;
    }

    user_start_playback(step, false, button);
}

static void handle_button_release(hal_button_id_t button)
{
    if (s_state != FSM_STATE_USER_TURN)
    {
        return;
    }

    if (!s_user.playback_active)
    {
        return;
    }

    if (s_user.active_from_uart)
    {
        return;
    }

    if (button != s_user.active_button)
    {
        return;
    }

    s_user.release_received = true;
}

static void process_button_events(void)
{
    hal_button_event_t event;
    while (hal_buttons_pop(&event))
    {
        if (event.type == HAL_BUTTON_EVENT_PRESS)
        {
            handle_button_press(event.button);
        }
        else
        {
            handle_button_release(event.button);
        }
    }
}

static void process_uart_step_queue(void)
{
    if (s_state != FSM_STATE_USER_TURN)
    {
        return;
    }

    if (!s_user.expect_ready || s_user.playback_active)
    {
        return;
    }

    uint8_t step = 0U;
    if (!deque_uart_step(&step))
    {
        return;
    }

    if (step != (s_user.expected_step & 0x03U))
    {
        transition_to_fail();
        return;
    }

    user_start_playback(step, true, HAL_BUTTON_S1);
}

static void handle_user_state(void)
{
    user_prepare_next();
    process_button_events();
    process_uart_step_queue();

    if (!s_user.playback_active)
    {
        return;
    }

    if (!hal_clock_expired(s_user.playback_start_ms, s_user.min_duration))
    {
        return;
    }

    if (s_user.active_from_uart || s_user.release_received)
    {
        conclude_user_step();
    }
}

static void begin_new_game_anchor(void)
{
    s_sequence_start_state = s_anchor_state;
    s_sequence_end_state = s_sequence_start_state;
    s_sequence_length = 1U;
    s_simon.initialised = false;
    s_user.playback_active = false;
}

static void handle_reset_state(void)
{
    if (!s_reset_pending)
    {
        return;
    }

    if (s_force_initial_seed)
    {
        s_force_initial_seed = false;
        s_has_pending_seed = false;
        lfsr_seed(&s_lfsr, s_initial_seed);
        s_anchor_state = lfsr_get_state(&s_lfsr);
    }
    else if (s_has_pending_seed)
    {
        s_has_pending_seed = false;
        lfsr_seed(&s_lfsr, s_pending_seed);
        s_anchor_state = lfsr_get_state(&s_lfsr);
    }
    else
    {
        lfsr_set_state(&s_lfsr, s_anchor_state);
    }

    s_anchor_state = lfsr_get_state(&s_lfsr);
    begin_new_game_anchor();

    s_state = FSM_STATE_SIMON_TURN;
    s_reset_pending = false;
}

static void handle_success_state(void)
{
    if (!s_success.armed)
    {
        return;
    }

    if (!hal_clock_expired(s_success.start_ms, s_success.delay_ms))
    {
        return;
    }

    ui_clear();
    s_sequence_length += 1U;

    s_success.armed = false;
    s_simon.initialised = false;
    s_state = FSM_STATE_SIMON_TURN;
}

static void start_highscore_prompt_if_needed(void)
{
    if (!highscore_is_top_score(s_last_score))
    {
        enter_reset_state();
        return;
    }

    uart_start_name_prompt();
    s_name_result.available = false;
    s_state = FSM_STATE_NAME_ENTRY;
}

static void handle_fail_state(void)
{
    if (s_fail.phase == 0U)
    {
        if (!hal_clock_expired(s_fail.phase_start_ms, s_fail.delay_ms))
        {
            return;
        }
        ui_show_score(s_last_score);
        s_fail.phase = 1U;
        s_fail.phase_start_ms = hal_clock_millis();
        return;
    }

    if (s_fail.phase == 1U)
    {
        if (!hal_clock_expired(s_fail.phase_start_ms, s_fail.delay_ms))
        {
            return;
        }
        ui_clear();
        s_fail.phase = 2U;
        s_fail.phase_start_ms = hal_clock_millis();
        return;
    }

    if (!hal_clock_expired(s_fail.phase_start_ms, s_fail.delay_ms))
    {
        return;
    }

    s_anchor_state = s_sequence_end_state;
    start_highscore_prompt_if_needed();
}

static void transmit_highscores(void)
{
    uint8_t count = highscore_count();
    for (uint8_t i = 0U; i < count; ++i)
    {
        const highscore_entry_t *entry = highscore_get(i);
        if (entry == 0)
        {
            continue;
        }
        if (entry->name_length > 0U)
        {
            hal_uart_write_buffer((const uint8_t *)entry->name, entry->name_length);
        }
        hal_uart_write_byte(' ');
        uart_write_score(entry->score);
    }
}

static void handle_name_entry_state(void)
{
    if (!s_name_result.available)
    {
        return;
    }

    highscore_record(s_last_score, s_name_result.name, s_name_result.length);
    transmit_highscores();

    enter_reset_state();
}

static void handle_uart_event(const uart_event_t *event)
{
    switch (event->type)
    {
    case UART_EVENT_STEP:
        queue_uart_step(event->data.step & 0x03U);
        break;
    case UART_EVENT_INC_FREQ:
        tones_increase_octave();
        update_active_frequency();
        break;
    case UART_EVENT_DEC_FREQ:
        tones_decrease_octave();
        update_active_frequency();
        break;
    case UART_EVENT_RESET:
        s_force_initial_seed = true;
        tones_reset_octave();
        enter_reset_state();
        break;
    case UART_EVENT_SEED_READY:
        s_pending_seed = event->data.seed;
        s_has_pending_seed = true;
        break;
    case UART_EVENT_NAME_COMPLETE:
        s_name_result.length = event->data.name.length;
        for (uint8_t i = 0U; i < s_name_result.length && i < HIGHSCORE_NAME_LIMIT; ++i)
        {
            s_name_result.name[i] = event->data.name.name[i];
        }
        s_name_result.available = true;
        break;
    default:
        break;
    }
}

void fsm_init(void)
{
    hal_clock_init();
    hal_buttons_init();
    hal_buzzer_init();
    delay_init();
    ui_init();
    tones_init(STUDENT_ID_XY);
    uart_init();
    highscore_init();

    lfsr_seed(&s_lfsr, s_initial_seed);
    s_anchor_state = lfsr_get_state(&s_lfsr);
    s_sequence_start_state = s_anchor_state;
    s_sequence_end_state = s_anchor_state;
    s_sequence_length = 1U;

    s_simon.initialised = false;
    s_user.playback_active = false;
    s_success.armed = false;
    s_name_result.available = false;
    s_uart_step_head = 0U;
    s_uart_step_tail = 0U;

    s_state = FSM_STATE_RESET;
    s_reset_pending = true;
    s_force_initial_seed = true;
}

void fsm_task(void)
{
    hal_buttons_poll();
    uart_service();

    uart_event_t event;
    while (uart_pop_event(&event))
    {
        handle_uart_event(&event);
    }

    switch (s_state)
    {
    case FSM_STATE_RESET:
        handle_reset_state();
        break;
    case FSM_STATE_SIMON_TURN:
        handle_simon_state();
        break;
    case FSM_STATE_USER_TURN:
        handle_user_state();
        break;
    case FSM_STATE_SUCCESS:
        handle_success_state();
        break;
    case FSM_STATE_FAIL:
        handle_fail_state();
        break;
    case FSM_STATE_NAME_ENTRY:
        handle_name_entry_state();
        break;
    default:
        enter_reset_state();
        break;
    }
}
