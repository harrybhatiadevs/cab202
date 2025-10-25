#include <avr/interrupt.h>

#include "fsm.h"

int main(void)
{
    cli();
    fsm_init();
    sei();

    while (1)
    {
        fsm_task();
    }
}
