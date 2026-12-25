#include <avr/io.h>
#include <avr/delay.h>
#include <avr/interrupt.h>
#include "stdout_config.h"
#include "u8g2.h"
#include "oled.h"
#include "adc.h"
#include "global_variables.h"

#define ERROR 1
#define SUCCESS 0

volatile char uart_msg_recieved[MSG_BUFLEN];
volatile uint8_t rx_msg_cmpl = 0;

void interrupt_init(void);
void timer_init(void);
void buttons_init(void);
void handle_incoming_uart_cmds(char *recieved_command);
void handle_outgoing_uart_cmds(void);

uint8_t wifi_connect_request = 0;
uint8_t wifi_disconnect_request = 0;
uint8_t wifi_shutdown_request = 0;
uint8_t send_adc_values_request = 0;
uint8_t wifi_status = WIFI_DISCONNECTED;

uint8_t uart_cmd_alrdy_sent = 0;

ISR(USART0_RX_vect){ //ta emot och hantera uart.
    static uint8_t i = 0;
    char ch = UDR0;

    if (ch == '\n' || ch == '\0') {
        uart_msg_recieved[i] = '\0';
        i = 0;
        rx_msg_cmpl = 1;
    } else if (ch == '\r') {
        // Ignorera r
    } else if (i < MSG_BUFLEN - 1) {
        uart_msg_recieved[i++] = ch;
    } else {
        i = 0; // Buffert full, börja om
    }
}

ISR(TIMER1_COMPA_vect){ //för att göra delays utan att störa annat. //anropas varje 1ms.
    ms_ticks++;
}

ISR(ADC_vect){ //körs när adc är klar

    switch (ADMUX) { //sparar x, eller y, eller kanonens ADC-värde.
        case 1:
            raw_adc_value_y = ADC;
            ADMUX = 2;
            break;
        case 2:
            raw_adc_value_bazooka = ADC;
            ADMUX = 0;
            break;
        default:
            raw_adc_value_x = ADC;
            ADMUX = 1;
            break;
    }

    adc_ready = 1;
}

void interrupt_init(){
    ADCSRA |= (1<<ADIE); //adc-interrupt.
    TIMSK1 |= (1<<ICIE1); //timer-interrupt.
    UCSR0B |= (1<<RXCIE0);
    sei();
}

// returnerar nuvarande tid i millisekunder.
// (ms_ticks är en global variabel styrd av timer1)
//atomic block för att 32bitars-läsningen inte ska bli trasig om värdet ändras samtidigt.
uint16_t millis(void){
    uint8_t sreg = SREG; // spara om interrupts var på eller av
    cli();
    uint32_t now = ms_ticks;
    SREG = sreg; // återställ till samma läge som innan
    return now;
}

void timer_init(){
    TCCR1B = (1 << WGM12) | (1<< CS11); //ctc (clear on compare)
    OCR1A  = 999; // (8000000 / (8 * 10000)) - 1 = 99 (interrupt vajre 1ms) (/8 prescaler.)
    TIMSK1 = (1 << OCIE1A);
}

void buttons_init(void){
    DDRD &= ~(1<<JOYSTICK_BTN_1); //pd6 input.
    DDRD &= ~(1<<JOYSTICK_BTN_2); //pd6 input.
    PORTD |= (1<<JOYSTICK_BTN_1); //pd6 pullup.
    PORTD |= (1<<JOYSTICK_BTN_2); //pd5 pullup.
}

void handle_incoming_uart_cmds(char *recieved_command){
    if(rx_msg_cmpl){
        cli(); // Pausa avbrott medan bufferten kopieras
        strcpy(recieved_command, (const char *)uart_msg_recieved); //kopiera meddelandet som tagits emot från uart till en säker sträng.
        rx_msg_cmpl = 0;
        sei(); //slå på avbrott igen

        if(!strcmp(recieved_command, "wifi_ok")){
            wifi_status = WIFI_CONNECTED;
        }else if(!strcmp(recieved_command, "wifi_nok")){
            wifi_status = WIFI_DISCONNECTED;
        }
    }
}

void uart_send_cmd_once(char cmd[MSG_BUFLEN]){
    if(!uart_cmd_alrdy_sent){
        printf("%s%c",cmd,'\0');
        uart_cmd_alrdy_sent = 1;
    }
}

void handle_outgoing_uart_cmds(void){
    if(wifi_connect_request){
        printf("wifi_connect%c", '\0');
        wifi_connect_request = 0;
    }
    if(wifi_disconnect_request){
        printf("wifi_disconnect%c", '\0');
        wifi_disconnect_request = 0;
    }
    if(wifi_shutdown_request){
        printf("wifi_shutdown%c", '\0');
        wifi_shutdown_request = 0;
    }
    if(send_adc_values_request){
        printf("%.2f%.2f%u%u", '\0');
        send_adc_values_request = 0;
    }
}

int main(void){
    uint32_t counter = 0;
    stdout = &mystream;
    uart_init();
    u8g2_t u8g2;
    oled_init(&u8g2);
    adc_init();
    interrupt_init();
    timer_init();
    buttons_init();

    char recieved_command[MSG_BUFLEN] = "\0";
    uint8_t screen_selection = HOME_SCREEN;

    while(1){
        
        handle_incoming_uart_cmds(recieved_command);

        if(adc_ready == 1){ //gör bara tunga grejer när adc är redo. ger snabb adc-respons, vilket är viktigt för systemet.
            adc_start_conversion();
            oled_main_display_loop(&u8g2, recieved_command, &screen_selection);

            if(screen_selection == RACE_SCREEN){
                send_adc_values_request = 1;
            }

            handle_outgoing_uart_cmds();
        }
    }
}