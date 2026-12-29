#ifndef _OLED_H_
#define _OLED_H_

#include "u8g2.h"
#include <stdint.h>
#include "global_variables.h"
#include "small_car_anim.h" 
#include "wifi_logo_image.h" 
#include "battery_angry.h"
#include "battery_dead.h"
#include "battery_full.h"
#include "battery_sad.h"
#include "small_car_static.h"
#include "main_screen_1.h"
#include "main_screen_selection_animation.h"
#include "arrow_left.h"
#include "arrow_right.h"
#include "optn_selection.h"
#include "wifi_logo_sad.h"
#include "wifi_logo_off.h"
#include "animation_wifi_logo_connecting.h"

#define OLED_CS PD7
#define OLED_DC PC2
#define OLED_RST PC3
#define SS PB4
#define MOSI PB5
#define SCK PB7

#define OLED_CS_LOW() (PORTD &= ~(1 << OLED_CS))
#define OLED_CS_HIGH() (PORTD |= (1 << OLED_CS))
#define OLED_DC_LOW() (PORTC &= ~(1 << OLED_DC))
#define OLED_DC_HIGH() (PORTC |= (1 << OLED_DC))
#define OLED_RST_LOW() (PORTC &= ~(1 << OLED_RST))
#define OLED_RST_HIGH() (PORTC |= (1 << OLED_RST))

#define U8G2_MAIN_FONT u8g2_font_helvR08_tr //8 px hög.
#define U8G2_DEBUG_FONT u8g2_font_5x7_tf //6 pixlar hög.
#define U8G2_OPTNS_FONT u8g2_font_helvR08_tr
//tidigare: u8g2_font_helvR08_tr

void spi_init(void);
void spi_send(const uint8_t *arg_ptr, uint8_t arg_int);
uint8_t oled_gpio_cb(u8x8_t* u8x8, uint8_t msg, uint8_t arg_int, void* arg_ptr);
uint8_t oled_byte_cb(u8x8_t* u8x8, uint8_t msg, uint8_t arg_int, void* arg_ptr);
void oled_init(u8g2_t *u8g2);

void oled_draw_text(u8g2_t *u8g2, uint16_t x, uint8_t y, uint16_t x2, uint8_t y2, char txt[64], char txt2[64]);
void oled_draw_screen(u8g2_t *u8g2, char recieved_command[MSG_BUFLEN], uint8_t *screen_selection);
void draw_wifi_connecting_animation(u8g2_t *u8g2);
void oled_draw_adc_values(u8g2_t *u8g2);
void handle_menu_selection(uint8_t joystick_direction, uint8_t *frame, uint8_t *screen_selection, uint8_t animation_direction);
uint8_t handle_home_icons_animations(uint8_t joystick_direction, uint8_t *frame, uint8_t *animation_direction);
void oled_draw_home_screen(u8g2_t *u8g2, uint8_t frame);
void oled_draw_optns_screen(u8g2_t *u8g2, uint8_t joystick_direction_x, uint8_t joystick_direction_y, uint8_t *adc_debug_mode, uint8_t *top_panel_mode, uint8_t *wifi_mode);
void oled_draw_help_screen(u8g2_t *u8g2, char *recieved_command);
void oled_draw_race_screen(u8g2_t *u8g2, char recieved_command[MSG_BUFLEN]);
void oled_draw_top_panel(u8g2_t *u8g2, uint8_t adc_debug_mode, uint8_t wifi_mode);
void oled_printf(u8g2_t *u8g2, uint8_t x, uint8_t y, const char *format, ...);


#endif