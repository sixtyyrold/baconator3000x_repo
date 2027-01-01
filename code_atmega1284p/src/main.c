#include <avr/io.h>
#include <avr/delay.h>
#include <avr/interrupt.h>
#include "stdout_config.h"
#include "u8g2.h"
#include "oled.h"
#include "adc.h"
#include "global_variables.h"
#include <ctype.h>
#include <stdlib.h>
#include "menu_fsm.h"
#include <util/atomic.h>
#include <string.h>
#include <avr/wdt.h>

#define ERROR 1
#define SUCCESS 0

//behöver ingen hög uppdateringsfrekvens för såpass enkla animationer. låg fps ger högre frekvens för ADC-konverteringarna.
#define DISPLAY_FPS 10

volatile char uart_msg_recieved[MSG_BUFLEN];
volatile uint8_t rx_msg_cmpl = 0;
volatile uint32_t milliseconds = 0;
volatile uint8_t display_update_request = 0;
volatile uint16_t display_interval = 0;

char alert_message[64] = "default_alert_msg";

volatile uint8_t car1_check_status_request = 0;
volatile uint8_t car2_check_status_request = 0;
volatile uint8_t car3_check_status_request = 0;

volatile uint32_t car_milliseconds_timer[3] = {0,0,0};

void interrupt_init(void);
void timer_init(void);
void buttons_init(void);
void handle_incoming_uart_cmds(char *recieved_command);
void handle_outgoing_uart_cmds(void);
uint8_t distance_data_is_valid(char *recieved_command);
void handle_distance_data(char *recieved_command);

//utgående kommandon:
uint8_t wifi_connect_request = 0;
uint8_t wifi_disconnect_request = 0;
uint8_t wifi_shutdown_request = 0;
uint8_t send_adc_values_request = 0;
uint8_t car_topic_change_request[3] = {0,0,0};

volatile uint16_t alert_milliseconds = 0;
volatile uint16_t alert_milliseconds_count_to = 3000;
volatile uint8_t alert_display_request = 0;

//inkommande kommandon:
uint8_t wifi_status = WIFI_SHUTDOWN;
uint8_t mqtt_status = MQTT_DISCONNECTED;
uint8_t battery_status = BATTERY_QUARTER;

uint8_t car_distances[3] = {0,0,0}; //ska innehålla distansdata för bil 0, bil 1 och bil 2.
uint8_t car_online_status[3] = {0,0,0};

ISR(USART0_RX_vect){ //ta emot och hantera uart.
    static uint8_t i = 0;
    char ch = UDR0;

    if (rx_msg_cmpl) return;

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
    static uint16_t display_milliseconds = 0;
    
    if(display_milliseconds >= display_interval){ //1fps.
        display_milliseconds = 0;
        display_update_request = 1;
    }

    if(car_milliseconds_timer[0] >= 3000){ //bil1 timeout.
        car_online_status[0] = OFFLINE;
    }

    if(car_milliseconds_timer[1] >= 3000){ //bil2 timeout.
        car_online_status[1] = OFFLINE;
    }

    if(car_milliseconds_timer[2] >= 3000){ //bil3 timeout.
        car_online_status[2] = OFFLINE;
    }

    if(alert_milliseconds <= alert_milliseconds_count_to && alert_display_request){
        alert_milliseconds++;
    }else{
        alert_display_request = 0;
    }

    car_milliseconds_timer[0]++;
    car_milliseconds_timer[1]++;
    car_milliseconds_timer[2]++;    
    display_milliseconds++;
    milliseconds++;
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
    TIMSK1 |= (1<<OCIE1A); //timer-interrupt.
    UCSR0B |= (1<<RXCIE0);
    sei();
}

// returnerar nuvarande tid i millisekunder.
// (ms_ticks är en global variabel styrd av timer1)
//atomic block för att 32bitars-läsningen inte ska bli trasig om värdet ändras samtidigt.
/*
uint32_t millis(void){
    uint8_t sreg = SREG; // spara om interrupts var på eller av
    cli();
    uint32_t now = milliseconds;
    SREG = sreg; // återställ till samma läge som innan
    return now;
}
*/

void timer_init(){
    TCCR1B = (1 << WGM12) | (1<< CS11); //ctc (clear on compare)
    OCR1A  = 999; // (8000000 / (8 * 10000)) - 1 = 99 (interrupt vajre 1ms) (/8 prescaler.)
    TIMSK1 = (1 << OCIE1A);
}

void buttons_init(void){
    DDRD &= ~(1<<JOYSTICK_BTN_1); //pd6 input.
    DDRD &= ~(1<<JOYSTICK_BTN_2); //pd5 input.
    PORTD |= (1<<JOYSTICK_BTN_1); //pd6 pullup.
    PORTD |= (1<<JOYSTICK_BTN_2); //pd5 pullup.
}

void handle_incoming_uart_cmds(char *recieved_command){
    if(rx_msg_cmpl){
        cli(); // Pausa avbrott medan bufferten kopieras
        strcpy(recieved_command, (const char *)uart_msg_recieved); //kopiera meddelandet som tagits emot från uart till en säker sträng.
        rx_msg_cmpl = 0;
        sei(); //slå på avbrott igen

        if(!strcmp(recieved_command, "wifi_ok"))
        {
            wifi_status = WIFI_CONNECTED;

        }else if(!strcmp(recieved_command, "wifi_nok"))
        {

            wifi_status = WIFI_DISCONNECTED;
            mqtt_status = MQTT_DISCONNECTED;
            for(int i = 0; i < 3; i++) car_online_status[i] = OFFLINE; //sätt alla bilarnas status till offline.

        }else if(!strcmp(recieved_command, "wifi_off"))
        {
            wifi_status = WIFI_SHUTDOWN;
            mqtt_status = MQTT_DISCONNECTED;
            for(int i = 0; i < 3; i++) car_online_status[i] = OFFLINE;
        }else if(!strcmp(recieved_command, "wifi_connecting"))
        {
            wifi_status = WIFI_CONNECTING;
        
        }else if(!strcmp(recieved_command, "mqtt_nok"))
        {
            mqtt_status = MQTT_DISCONNECTED;
            for(int i = 0; i < 3; i++) car_online_status[i] = OFFLINE;

        }else if(!strcmp(recieved_command, "mqtt_ok"))
        {
            wifi_status = WIFI_CONNECTED;
            mqtt_status = MQTT_CONNECTED;

        }else if(!strcmp(recieved_command, "b_empty"))
        {
            battery_status = BATTERY_EMPTY;
        
        }else if(!strcmp(recieved_command, "b_quarter"))
        {
            battery_status = BATTERY_QUARTER;
        
        }else if(!strcmp(recieved_command, "b_half"))
        {
            battery_status = BATTERY_HALF;
        
        }else if(!strcmp(recieved_command, "b_full"))
        {
            battery_status = BATTERY_FULL;
        
        }else if(!strcmp(recieved_command, "b_charging"))
        {
            battery_status = BATTERY_CHARGING;
        
        }else if(!strcmp(recieved_command, "b_notcharging"))
        {
            battery_status = BATTERY_NOTCHARGING;
        }else
        {
            if(wifi_status == WIFI_CONNECTED && mqtt_status == MQTT_CONNECTED){ //bryr sig bara om distansdata om wi-fi och mqtt är anslutet.
                if(distance_data_is_valid(recieved_command))
                {
                    handle_distance_data(recieved_command); //
                }
            }      
        }
        oled_alert(2500, "cmd: %s", recieved_command); //debug: skriver ut kommandot. i 2500 millisekunder.
    }
}

//kolla att formatet är: 0,255\0 eller 1,255\0 eller 2,255\0
uint8_t distance_data_is_valid(char *recieved_command){

    unsigned char c = recieved_command[0];

    if(c != '0' && c != '1' && c != '2') return 0; //kolla att första tecknet är 1, 2, eller 3.

    for(int i = 1; i < 6; i++)
    {
        c = recieved_command[i];

        if(i == 1 && c != ',') return 0; //tecken med index 1 ska vara ett kommatecken.

        if(!isdigit(c) && c != '\0' && i > 1) return 0; //ogiltigt tecken.

        if(c == '\0'){
            if(i < 3) return 0; //strängen avslutades för tidigt.
            else return 1; //giltigt distansformat.
        }

    }
    return 0; //för lång sträng.
}

//gör om distansdatan (sträng) till ett bilnummer och distansvärde för denna bil. sparas i globala variabler (argumenten).
//hanterar också online-status för bilarna, tillsammans med timeout (3 sekunder) från ISR.
void handle_distance_data(char *recieved_command){
    uint8_t car_number = (uint8_t)(recieved_command[0] - '0'); //konverterar första tecknet till decimal och sparar i car_number.
    car_distances[car_number] = atoi(&recieved_command[2]);

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE){ //uint16_t är 2 bytes, därför måste atomic block göras.
        car_milliseconds_timer[car_number] = 0; //timer för given bill sätts till noll och räknare börjar räkna i 3 sekunder i ISR.
    }

    car_online_status[car_number] = ONLINE;
}

void handle_outgoing_uart_cmds(void){

    if(wifi_connect_request){
        printf("wifi_connect%c", '\0');
        wifi_connect_request = 0;
    }else if(wifi_disconnect_request){
        printf("wifi_disconnect%c", '\0');
        wifi_disconnect_request = 0;
    }else if(wifi_shutdown_request){
        printf("wifi_shutdown%c", '\0');
        wifi_shutdown_request = 0;
    }else if(car_topic_change_request[0] == 1){
        printf("car1%c", '\0');
        car_topic_change_request[0] = 0;
    }else if(car_topic_change_request[1] == 1){
        printf("car2%c", '\0');
        car_topic_change_request[1] = 0;
    }else if(car_topic_change_request[2] == 1){
        printf("car3%c", '\0');
        car_topic_change_request[2] = 0;
    }else if(send_adc_values_request)
    {
        if(wifi_status == WIFI_CONNECTED && mqtt_status == MQTT_CONNECTED) //format: 1.00,-1.00,1,0\0
        {
            printf("%.2f,%.2f,%u,%u%c",adc_convert_to_percentage_x(),adc_convert_to_percentage_y(),JOYSTICK_BTN_1_PRESSED,adc_get_bazooka_value(), '\0');
            send_adc_values_request = 0; //vilken bil som tar emot meddelandet bestäms av esp32. men vilken bil som valts väljs av avr genom menyn.
        }
    }
}

int main(void){

    uint32_t counter = 0;
    stdout = &mystream;
    uart_init();
    u8g2_t u8g2;
    oled_init(&u8g2);
    adc_init();
    display_interval = (1000/DISPLAY_FPS); //1000 millisekunder/frekvens ger perioden i millisekunder.
    interrupt_init();
    timer_init();
    buttons_init();

    char recieved_command[MSG_BUFLEN] = "\0";
    ScreenState screen_state = SCREEN_HOME;
    ScreenSelection screen_selection = RACE_SELECTED;
    OptnSelection optn_selection = OPTN1_SELECTED;
    CarSelection car_selection = CAR1_SELECTED;

    uint8_t home_frame = 0;
    uint8_t animation_dir = IDLE;

    uint8_t adc_debug_mode = ADC_NO_DEBUG;
    uint8_t top_panel_mode = 1;
    uint8_t wifi_optn = 0;

    uint8_t joystick_input_x = IDLE;
    uint8_t joystick_input_y = IDLE;

    uint8_t joystick_input_x_buffer = IDLE;

    uint8_t display_update_request_copy = 0;

    wdt_enable(WDTO_2S);

    //rita välkomstskärm.

    while(1){
        wdt_reset(); //watchdog.

        handle_incoming_uart_cmds(recieved_command); //hanterar inkommande uart-kommandon.

        if(adc_ready == 1){ //gör bara tunga grejer när adc är redo. ger snabb adc-respons, vilket är viktigt för systemet.

            if(display_update_request){
                display_update_request_copy = display_update_request;
                display_update_request = 0;
            }

            adc_start_conversion();

            joystick_input_x = get_joystick_direction_x_rising_edge();
            joystick_input_y = get_joystick_direction_y_rising_edge();

            if(joystick_input_x != IDLE){
                joystick_input_x_buffer = joystick_input_x; //sparar ner och nollställer bara när displayen reagerat på den. så den koms ihåg ifall displayen inte reagerat på den ännu.
            }
            
            //knapptryck som styr menyval.
            handle_menu_selection(screen_selection, &screen_state, car_selection, animation_dir);
            
            //vad skärmen ska göra vid nuvarande tillstånd.
            switch(screen_state)
            {
                case SCREEN_HOME: //hemskärm
                    send_adc_values_request = 0;
                    if(display_update_request_copy){ //måste anropas samma frekvens som displayen.
                        handle_home_icons_animations(&joystick_input_x_buffer, &screen_selection, &home_frame, &animation_dir);
                    }
                    break;

                case SCREEN_OPTNS: //inställningar
                    handle_optns_selection(joystick_input_x, joystick_input_y, &optn_selection, &adc_debug_mode, &top_panel_mode, &wifi_optn);
                    joystick_input_x_buffer = IDLE; //nollställ så inte gammal input påverkar när man går tillbaks till hemskärm.
                    break;

                case SCREEN_RACE: //fjärrkontroll-läge
                    if(display_update_request_copy)
                    {
                        send_adc_values_request = 1; //skicka joystick-värdena med samma frekvens som displayen, för att högfrekvent spam.
                    }

                    joystick_input_x_buffer = IDLE; //nollställ så inte gammal input påverkar när man går tillbaks till hemskärm.
                    break;

                case SCREEN_CAR_SELECT: //val av bil-skärm
                    handle_car_selection(joystick_input_x, &car_selection);

                    joystick_input_x_buffer = IDLE; //nollställ så inte gammal input påverkar när man går tillbaks till hemskärm.
                    break;
                case SCREEN_EXIT:

                    joystick_input_x_buffer = IDLE; //nollställ så inte gammal input påverkar när man går tillbaks till hemskärm.
                    break;
                default:
                    break;
            }

            //uppdaterar och ritar upp skärmen med nya informationen från tillståndsmaskinen och anropen.
            if(display_update_request_copy){
                oled_draw_screen(&u8g2, recieved_command, screen_state, optn_selection, car_selection, home_frame, adc_debug_mode, top_panel_mode, wifi_optn);
                display_update_request_copy = 0;
            }

            handle_outgoing_uart_cmds(); //väntar också på adc-värden innan den skickar något utgående uart-cmd.
        }
    }
}