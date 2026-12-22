#ifndef _ADC_H
#define _ADC_H

#define FILTER_FACTOR_X 0.27f
#define FILTER_FACTOR_Y 0.27f
#define ADC_NO_DEBUG 0
#define ADC_DEBUG 1
#define ADC_DEBUG_RAW 2


extern volatile uint8_t adc_ready;
extern volatile uint16_t raw_adc_value_x;
extern volatile uint16_t raw_adc_value_y;
extern volatile uint16_t raw_adc_value_bazooka;

// Extern: Vi deklarerar den bara, vi skapar inget minnesutrymme.

void adc_init(void);
void adc_start_conversion(void);
float adc_convert_to_percentage_x(void);
float adc_convert_to_percentage_y(void);
uint8_t adc_get_bazooka_value(void);
uint8_t get_joystick_direction_y_rising_edge(void);
uint8_t get_joystick_direction_x_rising_edge(void);

#endif