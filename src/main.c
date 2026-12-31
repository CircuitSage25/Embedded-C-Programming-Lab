/* ATmega328P at 16 MHz. Active-low push button on PD2 with internal pull-up. */
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>
#include <stdint.h>

#if F_CPU != 16000000UL
#error Configure this example for a 16 MHz ATmega328P
#endif

enum { STABLE_MS = 5, HEARTBEAT_MS = 10 };
static volatile uint8_t sampling = 1;
static volatile uint8_t run_length;

/* Any change restarts qualification, including a bounce between timer samples. */
ISR(INT0_vect)
{
    PINB = _BV(PB0);  /* Write-one-to-toggle, without disturbing other outputs. */
    sampling = 1;
    run_length = 0;
}

ISR(TIMER1_COMPA_vect)
{
    static uint8_t pressed;
    static uint8_t beats;
    PINB = _BV(PB1);
    if (++beats == HEARTBEAT_MS) {
        beats = 0;
        PINB = _BV(PB2);
    }
    if (sampling) {
        const uint8_t low = !(PIND & _BV(PD2));
        if (low == pressed) {
            run_length = 0;
            sampling = 0;
        } else if (++run_length == STABLE_MS) {
            pressed = low;
            if (pressed)
                PINB = _BV(PB5);
            run_length = 0;
            sampling = 0;
        }
    }
}

int main(void)
{
    DDRB = _BV(DDB0) | _BV(DDB1) | _BV(DDB2) | _BV(DDB5);
    DDRD &= (uint8_t)~_BV(DDD2);
    PORTD |= _BV(PD2);
    EICRA = _BV(ISC00);
    EIFR = _BV(INTF0);
    EIMSK = _BV(INT0);

    /* CTC, prescaler 64, 250 counts per compare event. */
    TCCR1A = 0;
    OCR1A = F_CPU / 64UL / 1000UL - 1;
    TIFR1 = _BV(OCF1A);
    TIMSK1 = _BV(OCIE1A);
    TCCR1B = _BV(WGM12) | _BV(CS11) | _BV(CS10);
    set_sleep_mode(SLEEP_MODE_IDLE);
    sei();
    for (;;)
        sleep_mode();
}
