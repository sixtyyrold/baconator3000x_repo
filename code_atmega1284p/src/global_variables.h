#ifndef GLOBAL_VARIABLES_H
#define GLOBAL_VARIABLES_H

#include <stdint.h>
#include <avr/io.h>

#define JOYSTICK_BTN_1 PD6
#define JOYSTICK_BTN_2 PD5
#define ERROR 1
#define SUCCESS 0
#define ONLINE 1
#define OFFLINE 0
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
#define BATTERY_NOTCHARGING 5
#define RIGHT 2
#define LEFT 1
#define IDLE 0
#define UP 2
#define DOWN 1
#define JOYSTICK_BTN_1_PRESSED ( (PIND & (1<<JOYSTICK_BTN_1)) == 0)
#define JOYSTICK_BTN_2_PRESSED ( (PIND & (1<<JOYSTICK_BTN_2)) == 0)
#define MSG_BUFLEN 64

//skärmtillstånden. enum, snyggare än massa defines.
typedef enum {
    SCREEN_HOME,
    SCREEN_RACE,
    SCREEN_CAR_SELECT,
    SCREEN_OPTNS,
    SCREEN_EXIT
} ScreenState;

//hemskärmens menyval, vilken ikon som är vald.
typedef enum {
    RACE_SELECTED,
    CAR_SELECT_SELECTED,
    OPTNS_SELECTED,
    EXIT_SELECTED
} ScreenSelection;

//optns-skärmens inställningsval.
typedef enum {
    OPTN1_SELECTED,
    OPTN2_SELECTED,
    OPTN3_SELECTED
} OptnSelection;

//car-select-skärmens bilval..
typedef enum {
    CAR1_SELECTED,
    CAR2_SELECTED,
    CAR3_SELECTED
} CarSelection;

extern volatile uint8_t top_panel_mode;
extern volatile ScreenState screen_state;
extern uint8_t car_topic_change_request[3];
extern uint8_t wifi_connect_request;
extern uint8_t car_distances[3]; //ska innehålla distansdata för bil 0, bil 1 och bil 2.
extern uint8_t car_online_status[3];
extern volatile uint8_t wifi_disconnect_request;
extern volatile uint8_t wifi_shutdown_request;
extern uint8_t send_adc_values_request;
volatile uint16_t wifi_timeout_milliseconds;
volatile uint16_t wifi_timeout_time;
extern char time_string[7];

extern char alert_message[64];
extern volatile uint8_t alert_display_request;
extern volatile uint16_t alert_milliseconds;
extern volatile uint16_t alert_milliseconds_count_to;

extern uint8_t car_number; // innehåller 1: bil 1, 2: bil 2, 3: bil 3, annars ogiltig.
extern uint8_t car_distances[3]; //ska innehålla distansdata för bil 1, bil 2 och bil 3.

extern volatile uint32_t milliseconds;

extern uint8_t wifi_status;
extern uint8_t mqtt_status;
extern uint8_t battery_status;

extern volatile uint8_t car1_milliseconds;
extern volatile uint8_t car2_milliseconds;
extern volatile uint8_t car3_milliseconds;

extern volatile char uart_msg_recieved[MSG_BUFLEN];
extern volatile uint8_t rx_msg_cmpl;

extern uint8_t uart_cmd_alrdy_sent;

void uart_send_cmd_once(char cmd[MSG_BUFLEN]);

uint16_t millis(void);

#endif