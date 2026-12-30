#ifndef _MENU_FSM_H
#define _MENU_FSM_H

#include "u8g2.h"
#include <stdint.h>
#include "global_variables.h"

void handle_optns_selection(uint8_t joystick_direction_x, uint8_t joystick_direction_y, OptnSelection *optn_selection, uint8_t *adc_debug_mode_optn, uint8_t *top_panel_optn, uint8_t *wifi_optn);
void handle_menu_selection(ScreenSelection screen_selection, ScreenState *screen_state, CarSelection car_selection, uint8_t animation_direction);
void handle_home_icons_animations(uint8_t *joystick_direction_x_buffer, ScreenSelection *screen_selection, uint8_t *frame, uint8_t *animation_direction);
void handle_car_selection(uint8_t joystick_direction_x, CarSelection *car_selection);

#endif