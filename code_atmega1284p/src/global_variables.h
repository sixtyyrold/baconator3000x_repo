#ifndef GLOBAL_VARIABLES_H
#define GLOBAL_VARIABLES_H

#define JOYSTICK_BTN_1 PD6
#define JOYSTICK_BTN_2 PD5
#define ERROR 1
#define SUCCESS 0
#define WIFI_DISCONNECTED 0
#define WIFI_CONNECTED 1
#define WIFI_SHUTDOWN 2
#define WIFI_CONNECTING 3
#define MQTT_CONNECTED 1
#define MQTT_DISCONNECTED 0
#define BATTERY_EMPTY 0
#define BATTERY_QUARTER 1
#define BATTERY_HALF 2
#define BATTERY_FULL 3
#define BATTERY_CHARGING 4
#define HOME_SCREEN 0
#define RACE_SCREEN 1
#define OPTNS_SCREEN 2
#define HELP_SCREEN 3
#define RIGHT 2
#define LEFT 1
#define IDLE 0
#define UP 2
#define DOWN 1
#define JOYSTICK_BTN_1_PRESSED ( (PIND & (1<<JOYSTICK_BTN_1)) == 0)
#define JOYSTICK_BTN_2_PRESSED ( (PIND & (1<<JOYSTICK_BTN_2)) == 0)
#define MSG_BUFLEN 64

#define U8G2_MAIN_FONT u8g2_font_helvR08_tr //8 px hög.
#define U8G2_DEBUG_FONT u8g2_font_5x7_tf //6 pixlar hög.
#define U8G2_OPTNS_FONT u8g2_font_helvR08_tr
//tidigare: u8g2_font_helvR08_tr

extern volatile uint16_t timer_counter;
extern volatile uint16_t timer_count_to;
static volatile uint32_t ms_ticks;
extern volatile uint8_t delay_complete;

extern uint8_t wifi_status;
extern uint8_t mqtt_status;
extern uint8_t battery_status;

extern volatile char uart_msg_recieved[MSG_BUFLEN];
extern volatile uint8_t rx_msg_cmpl;

extern uint8_t uart_cmd_alrdy_sent;

void uart_send_cmd_once(char cmd[MSG_BUFLEN]);

extern uint8_t wifi_connect_request;
extern uint8_t wifi_disconnect_request;
extern uint8_t wifi_shutdown_request;
extern uint8_t send_adc_values_request;

extern uint8_t car_number; // innehåller 1: bil 1, 2: bil 2, 3: bil 3, annars ogiltig.
extern uint8_t car_distances[3]; //ska innehålla distansdata för bil 1, bil 2 och bil 3.

uint16_t millis(void);

#endif