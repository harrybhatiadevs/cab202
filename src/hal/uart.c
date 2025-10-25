#include "hal/uart.h"
#include "util_math.h"

#include <avr/interrupt.h>
#include <avr/io.h>

#ifndef F_CPU
#define F_CPU 3333333UL
#endif

#define UART_RX_CAPACITY 64U

static volatile uint8_t s_rx_buffer[UART_RX_CAPACITY];
static volatile uint8_t s_rx_head = 0U;
static volatile uint8_t s_rx_tail = 0U;

ISR(USART0_RXC_vect)
{
    uint8_t data = USART0.RXDATAL;
    uint8_t next_tail = (uint8_t)((s_rx_tail + 1U) % UART_RX_CAPACITY);
    if (next_tail != s_rx_head)
    {
        s_rx_buffer[s_rx_tail] = data;
        s_rx_tail = next_tail;
    }
}

void hal_uart_init(void)
{
    PORTA.DIRSET = PIN1_bm;
    PORTA.DIRCLR = PIN0_bm;
    PORTA.PIN0CTRL = PORT_PULLUPEN_bm;

    USART0.CTRLA = 0;
    USART0.CTRLB = 0;
    USART0.CTRLC = USART_CMODE_ASYNCHRONOUS_gc | USART_SBMODE_1BIT_gc | USART_CHSIZE_8BIT_gc;

    uint32_t baud_value = util_u32_div_round(F_CPU << 2, 9600U);
    USART0.BAUD = (uint16_t)baud_value;

    s_rx_head = 0U;
    s_rx_tail = 0U;

    USART0.CTRLA = USART_RXCIE_bm;
    USART0.CTRLB = USART_RXEN_bm | USART_TXEN_bm;
}

bool hal_uart_read_byte(uint8_t *byte)
{
    if (s_rx_head == s_rx_tail)
    {
        return false;
    }

    *byte = s_rx_buffer[s_rx_head];
    s_rx_head = (uint8_t)((s_rx_head + 1U) % UART_RX_CAPACITY);
    return true;
}

void hal_uart_write_byte(uint8_t byte)
{
    while ((USART0.STATUS & USART_DREIF_bm) == 0U)
    {
    }
    USART0.TXDATAL = byte;
}

void hal_uart_write_buffer(const uint8_t *data, uint8_t length)
{
    for (uint8_t i = 0; i < length; ++i)
    {
        hal_uart_write_byte(data[i]);
    }
}
