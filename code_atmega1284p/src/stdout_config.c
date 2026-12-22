#include <stdio.h>
#include <stdint.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include "stdout_config.h"

static int stdout_putchar(unsigned char ch, FILE *stream)
{
    if (UART_wait_for_tx_ready() == ERROR)
        return _FDEV_ERR;
    else
        UDR0 = ch;

    return SUCCESS;
}

void uart_init(void){
	UCSR0A = 0;     //normal mode: baud = (fcpu / 16(UBRR + 1)) = 
	UBRR0H = 0; UBRR0L = 12;     //baud rate: 38400. för 9600: värdet 51.
	UCSR0B = (1<<RXEN0)|(1<<TXEN0);	     //aktivera RX och TX.
	UCSR0C |= (1<<UCSZ00) | (1<<UCSZ01);     //8 databitar, 1 stoppbit.
}

uint8_t UART_wait_for_tx_ready(void)
{
    uint16_t counter = 0;

    while (UDRE_NOT_EMPTY)
    {
        if (counter++ > 10000)
            return ERROR;
    }
    return SUCCESS;
}

FILE mystream = FDEV_SETUP_STREAM(stdout_putchar, NULL, _FDEV_SETUP_WRITE);