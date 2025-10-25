#include "uart.h"
#include "hal/uart.h"
#include "hal/clock.h"

#include <stdbool.h>

#define UART_QUEUE_CAPACITY 8U
#define NAME_TIMEOUT_MS 5000U

static uart_event_t s_queue[UART_QUEUE_CAPACITY];
static uint8_t s_head = 0U;
static uint8_t s_tail = 0U;

static bool s_name_active = false;
static bool s_name_received_input = false;
static uint8_t s_name_length = 0U;
static char s_name_buffer[HIGHSCORE_NAME_LIMIT];
static uint32_t s_name_prompt_ms = 0U;
static uint32_t s_name_last_input_ms = 0U;

static bool s_seed_active = false;
static uint8_t s_seed_digits = 0U;
static uint32_t s_seed_value = 0U;

static uint8_t s_inc_pos = 0U;
static uint8_t s_dec_pos = 0U;
static uint8_t s_reset_pos = 0U;

static void queue_push(const uart_event_t *event)
{
    uint8_t next_tail = (uint8_t)((s_tail + 1U) % UART_QUEUE_CAPACITY);
    if (next_tail == s_head)
    {
        return;
    }
    s_queue[s_tail] = *event;
    s_tail = next_tail;
}

static void push_step(uint8_t step)
{
    uart_event_t event;
    event.type = UART_EVENT_STEP;
    event.data.step = step;
    queue_push(&event);
}

static void push_simple(uart_event_type_t type)
{
    uart_event_t event;
    event.type = type;
    queue_push(&event);
}

static void push_seed(uint32_t seed)
{
    uart_event_t event;
    event.type = UART_EVENT_SEED_READY;
    event.data.seed = seed;
    queue_push(&event);
}

static void push_name_result(void)
{
    uart_event_t event;
    event.type = UART_EVENT_NAME_COMPLETE;
    event.data.name.length = s_name_length;
    for (uint8_t i = 0; i < s_name_length; ++i)
    {
        event.data.name.name[i] = s_name_buffer[i];
    }
    queue_push(&event);
}

static void reset_seed_state(void)
{
    s_seed_active = false;
    s_seed_digits = 0U;
    s_seed_value = 0U;
}

static bool is_hex_lower(uint8_t value, uint8_t *nibble)
{
    if (value >= '0' && value <= '9')
    {
        *nibble = (uint8_t)(value - '0');
        return true;
    }
    if (value >= 'a' && value <= 'f')
    {
        *nibble = (uint8_t)(10U + (value - 'a'));
        return true;
    }
    return false;
}

static uint8_t update_token(uint8_t position, uint8_t input, const char *token, uint8_t length)
{
    if (input == token[position])
    {
        position += 1U;
        if (position == length)
        {
            return length;
        }
        return position;
    }
    if (input == token[0])
    {
        return 1U;
    }
    return 0U;
}

static void process_seed(uint8_t value)
{
    if (value == '\n' || value == '\r')
    {
        reset_seed_state();
        return;
    }

    uint8_t nibble = 0U;
    if (!is_hex_lower(value, &nibble))
    {
        reset_seed_state();
        return;
    }

    s_seed_value = (s_seed_value << 4) | nibble;
    s_seed_digits += 1U;

    if (s_seed_digits == 8U)
    {
        push_seed(s_seed_value);
        reset_seed_state();
    }
}

static void finish_name_entry(void)
{
    push_name_result();
    s_name_active = false;
    s_name_received_input = false;
    s_name_length = 0U;
}

static void handle_name_char(uint8_t value)
{
    uint32_t now = hal_clock_millis();

    if (value == '\r')
    {
        return;
    }

    if (value == '\n')
    {
        finish_name_entry();
        return;
    }

    if (s_name_length < HIGHSCORE_NAME_LIMIT)
    {
        s_name_buffer[s_name_length] = (char)value;
        s_name_length += 1U;
    }

    s_name_received_input = true;
    s_name_last_input_ms = now;
}

static void update_name_timeout(void)
{
    if (!s_name_active)
    {
        return;
    }

    uint32_t now = hal_clock_millis();

    if (!s_name_received_input)
    {
        if (hal_clock_expired(s_name_prompt_ms, NAME_TIMEOUT_MS))
        {
            finish_name_entry();
        }
        return;
    }

    if (hal_clock_expired(s_name_last_input_ms, NAME_TIMEOUT_MS))
    {
        finish_name_entry();
    }
}

static void handle_regular_char(uint8_t value)
{
    switch (value)
    {
    case '1':
    case 'q':
        push_step(0U);
        break;
    case '2':
    case 'w':
        push_step(1U);
        break;
    case '3':
    case 'e':
        push_step(2U);
        break;
    case '4':
    case 'r':
        push_step(3U);
        break;
    case ',':
    case 'k':
        push_simple(UART_EVENT_INC_FREQ);
        break;
    case '.':
    case 'l':
        push_simple(UART_EVENT_DEC_FREQ);
        break;
    case '0':
    case 'p':
        push_simple(UART_EVENT_RESET);
        break;
    case '9':
    case 'o':
        reset_seed_state();
        s_seed_active = true;
        s_seed_digits = 0U;
        s_seed_value = 0U;
        break;
    case '\r':
    case '\n':
        s_inc_pos = 0U;
        s_dec_pos = 0U;
        s_reset_pos = 0U;
        break;
    default:
        s_inc_pos = update_token(s_inc_pos, value, "INC FREQ", 8U);
        if (s_inc_pos == 8U)
        {
            push_simple(UART_EVENT_INC_FREQ);
            s_inc_pos = 0U;
        }

        s_dec_pos = update_token(s_dec_pos, value, "DEC FREQ", 8U);
        if (s_dec_pos == 8U)
        {
            push_simple(UART_EVENT_DEC_FREQ);
            s_dec_pos = 0U;
        }

        s_reset_pos = update_token(s_reset_pos, value, "RESET", 5U);
        if (s_reset_pos == 5U)
        {
            push_simple(UART_EVENT_RESET);
            s_reset_pos = 0U;
        }
        break;
    }
}

void uart_init(void)
{
    hal_uart_init();
    s_head = 0U;
    s_tail = 0U;
    s_name_active = false;
    s_name_received_input = false;
    s_name_length = 0U;
    s_seed_active = false;
    s_inc_pos = 0U;
    s_dec_pos = 0U;
    s_reset_pos = 0U;
}

void uart_service(void)
{
    uint8_t value = 0U;
    while (hal_uart_read_byte(&value))
    {
        if (s_name_active)
        {
            handle_name_char(value);
            continue;
        }

        if (s_seed_active)
        {
            process_seed(value);
            continue;
        }

        handle_regular_char(value);
    }

    update_name_timeout();
}

bool uart_pop_event(uart_event_t *event)
{
    if (s_head == s_tail)
    {
        return false;
    }
    *event = s_queue[s_head];
    s_head = (uint8_t)((s_head + 1U) % UART_QUEUE_CAPACITY);
    return true;
}

void uart_start_name_prompt(void)
{
    uart_write_string("Enter name: ");
    s_name_active = true;
    s_name_received_input = false;
    s_name_length = 0U;
    s_name_prompt_ms = hal_clock_millis();
    s_name_last_input_ms = s_name_prompt_ms;
}

bool uart_name_in_progress(void)
{
    return s_name_active;
}

void uart_write_string(const char *text)
{
    if (text == NULL)
    {
        return;
    }
    const uint8_t *ptr = (const uint8_t *)text;
    uint8_t length = 0U;
    while (ptr[length] != 0U)
    {
        length += 1U;
    }
    if (length > 0U)
    {
        hal_uart_write_buffer(ptr, length);
    }
}

void uart_write_score(uint16_t score)
{
    char buffer[4] = {0};
    uint8_t index = 0U;
    uint16_t value = score;

    while (value >= 1000U)
    {
        value -= 1000U;
    }

    uint16_t divisors[3] = {100U, 10U, 1U};
    for (uint8_t d = 0U; d < 3U; ++d)
    {
        uint8_t digit = 0U;
        uint16_t divisor = divisors[d];
        while (value >= divisor)
        {
            value -= divisor;
            digit += 1U;
        }
        if (digit > 0U || index > 0U || d == 2U)
        {
            buffer[index] = (char)('0' + digit);
            index += 1U;
        }
    }

    hal_uart_write_buffer((uint8_t *)buffer, index);
    hal_uart_write_byte('\n');
}
