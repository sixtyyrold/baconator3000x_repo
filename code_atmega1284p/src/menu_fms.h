#ifndef _MENU_FSM_H
#define _MENU_FSM_H

#include "u8g2.h"
#include <stdint.h>
#include "global_variables.h"

void handle_menu_selection(ScreenSelection screen_selection, ScreenState *screen_state, uint8_t animation_direction);
void handle_home_icons_animations(uint8_t joystick_direction, ScreenSelection *screen_selection, uint8_t *frame, uint8_t *animation_direction);

#endif