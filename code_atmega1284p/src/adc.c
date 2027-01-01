#include <avr/io.h>
#include <util/delay.h>
#include "adc.h"
#include "global_variables.h"

volatile uint8_t adc_ready = 1;
volatile uint16_t raw_adc_value_x = 512;
volatile uint16_t raw_adc_value_y = 512;
volatile uint16_t raw_adc_value_bazooka = 512;
// Här sker själva definitionen för variablerna (minnesutrymmet skapas).

float adc_convert_to_percentage_x(void){
    float adc_percentage_x = 0.0f;
    //static float filtered_adc_x_percentage = 0.0f;

    if(raw_adc_value_x >= 495){ //adc-värden 495 och större.
        adc_percentage_x = (( (float)raw_adc_value_x - 494.0f) / 529.0f);
    }else if(raw_adc_value_x <= 491){ //adc-värden 491 och mindre.
        adc_percentage_x = (( (float)raw_adc_value_x - 492.0f) / 492.0f);
    }else{ //dödzon, adc-värde mellan 492 och 494.
        adc_percentage_x = 0.0f;
    }

    if(adc_percentage_x >= 1.0f) adc_percentage_x = 1.0f;
    if(adc_percentage_x <= -1.0f) adc_percentage_x = -1.0f;

    //filtered_adc_x_percentage = (FILTER_FACTOR_X * adc_percentage_x + (1.0f - FILTER_FACTOR_X) * filtered_adc_x_percentage); //filtrerar procentvärdet.
    return adc_percentage_x;
}

float adc_convert_to_percentage_y(void){

    float adc_percentage_y = 0.0f;
    static float filtered_adc_y_percentage = 0.0f;

    if(raw_adc_value_y >= 519){ //hanterar adc-värden 519 och större.
        adc_percentage_y = ( (518.0f - (float)raw_adc_value_y) / 505.0f);
    }else if(raw_adc_value_y <= 514){ //hanterar adc-värden 514 och mindre.
        adc_percentage_y = ( (515.0f - (float)raw_adc_value_y) / 515.0f);
    }else{ //dödzon, (adc 516 till 518).
        adc_percentage_y = 0.0f;
    }

    if(adc_percentage_y >= 1.0f) adc_percentage_y = 1.0f;
    if(adc_percentage_y <= -1.0f) adc_percentage_y = -1.0f;

    //filtered_adc_y_percentage = (FILTER_FACTOR_Y * adc_percentage_y + (1.0f - FILTER_FACTOR_Y) * filtered_adc_y_percentage); //filtrerar procentvärdet.
    return adc_percentage_y;
}

//returnerar 0 för att bazooka ska stå still, 1 för att svänga vänster, 2 för att svänga höger.
uint8_t adc_get_bazooka_value(void){
    if(raw_adc_value_bazooka < 412){
        return 1;
    }else if(raw_adc_value_bazooka > 612){
        return 2;
    }else{ //dödzon, stå still.
        return 0;
    }
}

void adc_init(void){
	ADMUX = 0x00; //avref.
	ADCSRA |= (1<<ADEN); //adc enable.
    ADCSRA |= (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0); //256 prescaler.
}

//hanterar joystick-inputs för oled-menyerna.
uint8_t get_joystick_direction_x_rising_edge(void){
    static uint8_t joystick_has_been_released = 1;

    if(raw_adc_value_x < 550 && raw_adc_value_x > 440){
        joystick_has_been_released = 1;
    }

    if(joystick_has_been_released){
        if(raw_adc_value_x > 650){
            joystick_has_been_released = 0;
            return UP;
        }else if(raw_adc_value_x < 350){
            joystick_has_been_released = 0;
            return DOWN;
        }else{
            return IDLE;
        }
    }
    return IDLE;
}

//joystick 
uint8_t get_joystick_direction_y_rising_edge(void){
    static uint8_t joystick_has_been_released = 1;

    if(raw_adc_value_y < 580 && raw_adc_value_y > 450){
        joystick_has_been_released = 1;
    }

    if(joystick_has_been_released){
        if(raw_adc_value_y > 680){
            joystick_has_been_released = 0;
            return DOWN;
        }else if(raw_adc_value_y < 350){
            joystick_has_been_released = 0;
            return UP;
        }else{
            return IDLE;
        }
    }
    return IDLE;
}

void adc_start_conversion(void){
    adc_ready = 0;
	ADCSRA |= (1 << ADSC); //starta ny läsning.
}