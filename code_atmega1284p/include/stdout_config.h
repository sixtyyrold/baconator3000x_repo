#ifndef STDOUT_CONFIG_H_
#define STDOUT_CONFIG_H_

#include <stdio.h>
#include <stdint.h>

#define UDRE_NOT_EMPTY !(UCSR0A & (1<<UDRE0))
#define SUCCESS 0
#define ERROR 1

extern FILE mystream;
void uart_init(void);
uint8_t UART_wait_for_tx_ready(void);

#endif