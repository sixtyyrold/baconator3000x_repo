#include <avr/io.h>
#include <util/delay.h>
#include "stdout_config.h"
#include "u8g2.h"
#include "oled.h"
#include "adc.h"
#include "global_variables.h"

#include <stdint.h>
#include <string.h>

//lopaka

#define ERROR 1
#define SUCCESS 0

void spi_init(void){
    DDRB |= (1<<SCK) | (1<<MOSI) | (1<<SS); // mosi, sck, SS som output. SS som output för att säkerställa att avr agerar master.
    SPCR |= (1<<SPE) | (1<<MSTR); //aktivera spi, master, klockhastighet ck/4 för snabba oled-uppdateringar.
    SPSR |= (1<<SPI2X); //klockhastighet ck/2 för snabba oled-uppdateringar.
}

void spi_send(const uint8_t *arg_ptr, uint8_t arg_int){
    for (uint8_t i = 0; i < arg_int; i++) {
        SPDR = arg_ptr[i];
        while(!(SPSR & (1<<SPIF)));
    }
}

void oled_init(u8g2_t *u8g2){
    u8g2_Setup_ssd1306_128x64_noname_f(u8g2, U8G2_R0, oled_byte_cb, oled_gpio_cb);
    u8g2_InitDisplay(u8g2); 
    u8g2_SetPowerSave(u8g2, 0); //slå på displayen
    u8g2_SetFont(u8g2, U8G2_MAIN_FONT); //sätt font.
}

//main oled display-loop: hanterar allt displayen visar.
void oled_main_display_loop(u8g2_t *u8g2, char recieved_command[MSG_BUFLEN], uint8_t *screen_selection){
    static uint16_t counter = 0;
    static uint8_t frame = 0;
    static uint8_t joystick_direction_x = 0;
    static uint8_t joystick_direction_y = 0;
    static uint8_t home_icons_animation_direction = IDLE;

    //options: startvärden.
    static uint8_t adc_debug_mode = ADC_NO_DEBUG;
    static uint8_t top_panel_mode = 1;
    static uint8_t wifi_opttn = 0;

    if(counter >= 10) { //displayens uppdateringsfrekvens.

        joystick_direction_x = get_joystick_direction_x_rising_edge();
        joystick_direction_y = get_joystick_direction_y_rising_edge();
        

        u8g2_ClearBuffer(u8g2); //rensa gamla pixlarna.

        //sköter vilken skärm som visas.
        switch (*screen_selection){
            case HOME_SCREEN:
                handle_home_icons_animations(joystick_direction_x, &frame, &home_icons_animation_direction); //styr ikon-animationen.
                handle_menu_selection(joystick_direction_x, &frame, screen_selection, home_icons_animation_direction); //kollar knapptryck och ställer in menyval.
                //oled_printf(u8g2, 0, 10, "%u,%u,%u,%u", frame, JOYSTICK_BTN_1_PRESSED, *screen_selection, home_icons_animation_direction);
                oled_draw_home_screen(u8g2, frame); //ritar ut allt på hemskärmen (exakt vad som ritas bestäms av anropen ovan.)
                break;
            case RACE_SCREEN:
                oled_draw_race_screen(u8g2, recieved_command);
                break;
            case OPTNS_SCREEN:
                oled_draw_optns_screen(u8g2, joystick_direction_x, joystick_direction_y, &adc_debug_mode, &top_panel_mode, &wifi_opttn);
                break;
            case HELP_SCREEN:
                oled_draw_help_screen(u8g2, recieved_command);
                break;
            default:
                break;
        }

        //återgå till hemskärm om knapp 2 trycks.
        if(JOYSTICK_BTN_2_PRESSED) *screen_selection = HOME_SCREEN;

        //ritar upp topp-panelen, om det är aktiverat.
        if(top_panel_mode == 1){
            oled_draw_top_panel(u8g2, adc_debug_mode, wifi_opttn);
        }
        oled_printf(u8g2, 0, 22, "Esp: %s", recieved_command);
        u8g2_SendBuffer(u8g2); //uppdatera displayen med nya pixlarna.
        counter = 0;
    }
    counter++;
}

void oled_draw_optns_screen(u8g2_t *u8g2, uint8_t joystick_direction_x, uint8_t joystick_direction_y, uint8_t *adc_debug_mode_optn, uint8_t *top_panel_optn, uint8_t *wifi_optn){
    static uint8_t selection = 0;
    char on[3] = "ON";
    char off[4] = "OFF";

    if(joystick_direction_y == DOWN){
        if(selection < 2) selection++;
    }

    if(joystick_direction_y == UP){
        if(selection > 0) selection--;
    }

    u8g2_DrawStr(u8g2, 0, 23, "Optns:");
    u8g2_SetFont(u8g2, U8G2_OPTNS_FONT);
    printf("%u\n", selection);

    //navigerar mellan inställningarna.
    switch (selection){
        case 0:
            u8g2_DrawXBM(u8g2, 0, 26, 128, 9, optn_selection);
            if(joystick_direction_x != IDLE) *adc_debug_mode_optn = !*adc_debug_mode_optn; //toggle on/off, adc_debug.
            break;
        case 1:
            u8g2_DrawXBM(u8g2, 0, 38, 128, 9, optn_selection);
            if(joystick_direction_x != IDLE) *top_panel_optn = !*top_panel_optn; //toggle on/off, topp-panel.
            break;
        case 2: //wi-fi-inställningen markerad.
            u8g2_DrawXBM(u8g2, 0, 50, 128, 9, optn_selection);

            if(joystick_direction_x != IDLE){ //om joystick får puls åt något håll: skicka uart-request, en gång.
                *wifi_optn = !*wifi_optn;
                uart_cmd_alrdy_sent = 0;
                uart_send_cmd_once(*wifi_optn == 1 ? "wifi_connect" : "wifi_shutdown");
            }
            break;
        default:
            break;
     }

    u8g2_DrawStr(u8g2, 3, 33, "ADC Debug");
    u8g2_DrawStr(u8g2, 90, 33, *adc_debug_mode_optn ? on : off);
    u8g2_DrawStr(u8g2, 3, 45, "Top panel");
    u8g2_DrawStr(u8g2, 90, 45, *top_panel_optn? on : off);
    u8g2_DrawStr(u8g2, 3, 57, "Wi-Fi");
    u8g2_DrawStr(u8g2, 90, 57, *wifi_optn ? on : off);

    u8g2_SetFont(u8g2, U8G2_MAIN_FONT);
}

void oled_draw_help_screen(u8g2_t *u8g2, char *recieved_command){
    oled_printf(u8g2, 0, 30, "Esp: %s", recieved_command);
}

void oled_draw_race_screen(u8g2_t *u8g2, char recieved_command[MSG_BUFLEN]){
    static uint16_t starttime = 0;
    static uint8_t timer_running = 0;

    if (recieved_command[0] != '\0' && !timer_running) {
        starttime = millis();
        timer_running = 1;
    }

    u8g2_DrawStr(u8g2, 0, 22, "Race");
    u8g2_DrawStr(u8g2, 0, 32, "ESP32:");
    u8g2_DrawStr(u8g2, 45, 30, recieved_command);

    if (millis() - starttime > 400){ //om 400ms tid passerat:
        recieved_command[0] = '\0';
        timer_running = 0;
    }
}

void oled_draw_home_screen(u8g2_t *u8g2, uint8_t frame){

    u8g2_DrawXBM(u8g2, 0, 43, 128, 21, main_screen_bg); //ritar bakgrunden för menyn.
    u8g2_DrawXBM(u8g2, 31, 22, 67, 18, main_screen_selection_frames[frame]); //ritar ikonerna.

    //sköter texterna.
    if(frame <= 1){
        u8g2_DrawStr(u8g2, 54, 51, "Race");
    }else if(frame >= 4){
        u8g2_DrawStr(u8g2, 54, 51, "Help");
    }else{
        u8g2_DrawStr(u8g2, 49, 51, "Optns");
    }
}

//ställer in vilken skärm som visas beroende på vald ikon och knapptryck.
void handle_menu_selection(uint8_t joystick_direction, uint8_t *frame, uint8_t *screen_selection, uint8_t animation_direction){

    if(animation_direction == IDLE && JOYSTICK_BTN_1_PRESSED){
        if(*frame == 0){
            *screen_selection = RACE_SCREEN;
        }else if(*frame == 2){
            *screen_selection = OPTNS_SCREEN;
        }else if(*frame == 4){
            *screen_selection = HELP_SCREEN;
        }
    }
}

//sköter joystick-inputs, knapptryck för hemskärmen. returnerar menyval. (race, optns, eller help).
uint8_t handle_home_icons_animations(uint8_t joystick_direction, uint8_t *frame, uint8_t *animation_direction){
    static uint8_t frame_count = 0;
    static uint8_t joystick_has_been_released = 1;

    if(*animation_direction == IDLE){ //kolla bara ny input om ingen animation körs.
        *animation_direction = joystick_direction;
    }

    if(*animation_direction == RIGHT){ //animation: slidea ett steg höger i menyn (ett steg består av 2 frames).
        *frame = (*frame + 1) % 6; // loopar mellan 0-5.
        frame_count++;

        if(frame_count >= 2){ //här har den stegat 2 frames klart.
            frame_count = 0;
            *animation_direction = IDLE;
            joystick_has_been_released = 0;
        }

    }else if(*animation_direction == LEFT){ //animation: slidea ett steg vänster i menyn.
        if(*frame == 0) *frame = 6;
        (*frame)--;
        frame_count++;

        if(frame_count >= 2){ //här har den stegat 2 frames klart.
            frame_count = 0;
            *animation_direction = IDLE;
            joystick_has_been_released = 0;
        }
    }
}


void oled_printf(u8g2_t *u8g2, uint8_t x, uint8_t y, const char *format, ...) {//formatera och printa ut sträng på displayen, på valfri position.
    char str[64]; //buffert för den formatterade texten.

    va_list args; //variabel för att hantera extra argument.
    va_start(args, format); //initierar argumentlistan.
    vsnprintf(str, sizeof(str), format, args); //vsnprintf: formaterar texten mha en va_list med variadiska argument.
    va_end(args); //avslutar argumenthanteringen.

    //svart bakgrund bakom texten.
    u8g2_SetDrawColor(u8g2, 0);
    u8g2_DrawBox(u8g2, x, y-7, (5*strlen(str)), 7);

    //vit text.
    u8g2_SetDrawColor(u8g2, 1);
    u8g2_SetFont(u8g2, U8G2_DEBUG_FONT);
    u8g2_DrawStr(u8g2, x, y, str);

    u8g2_SetFont(u8g2, U8G2_MAIN_FONT);
}

//om anropad: denna funktion visar adc-värdena högst upp på skärmen.
void oled_draw_adc_values(u8g2_t *u8g2){
    oled_printf(u8g2, 0, 7, "%d", (int16_t)(adc_convert_to_percentage_x()*100));
    oled_printf(u8g2, 21, 7, "%d", (int16_t)(adc_convert_to_percentage_y()*100));
}

void draw_wifi_connecting_animation(u8g2_t *u8g2){
    static uint8_t frame = 0;
    if(frame > 3) frame = 0;
    u8g2_DrawXBM(u8g2, 106, 0, 11, 10, wifi_animation_frames[frame]);
    frame++;
}

void oled_draw_top_panel(u8g2_t *u8g2, uint8_t adc_debug_mode, uint8_t wifi_opttn){
    //u8g2_DrawLine(u8g2, 0, 13, 128, 13); //linje för topp-panelen.

    if(wifi_status == WIFI_CONNECTED){
        u8g2_DrawXBM(u8g2, 106, 0, 11, 10, wifi_logo); //rita wifi-loggan.
    }else if(wifi_status == WIFI_DISCONNECTED){
        u8g2_DrawXBM(u8g2, 106, 0, 9, 11, wifi_logo_sad); //rita wifi-sad-ikonen.
    }else if(wifi_status == WIFI_SHUTDOWN){
        u8g2_DrawXBM(u8g2, 106, 0, 11, 11, wifi_logo_off); //rita wifi-sad-ikonen.
    }else if(wifi_status == WIFI_CONNECTING){
        draw_wifi_connecting_animation(u8g2);
    }

    u8g2_DrawXBM(u8g2, 94, 0, 7, 11, battery_full); //rita batteri
    u8g2_DrawXBM(u8g2, 82, 0, 7, 11, battery_angry); //rita batteri
    u8g2_DrawXBM(u8g2, 70, 0, 7, 11, battery_sad); //rita batteri
    u8g2_DrawXBM(u8g2, 58, 0, 7, 11, battery_dead); //rita batteri

    if(adc_debug_mode == ADC_DEBUG){ //ritar ut adc-värdena om debug_mode == 1.
        oled_draw_adc_values(u8g2);
    }

}

//oled callback
uint8_t oled_gpio_cb(u8x8_t* u8x8, uint8_t msg, uint8_t arg_int, void* arg_ptr) {
    switch (msg) {
        case U8X8_MSG_GPIO_AND_DELAY_INIT:
            OLED_CS_HIGH();
            OLED_DC_HIGH();
            OLED_RST_HIGH();
            DDRD |= (1 << OLED_CS);
            DDRC |= (1 << OLED_DC) | (1 << OLED_RST);
            break;
        case U8X8_MSG_GPIO_RESET:
            if (arg_int)
                OLED_RST_HIGH();
            else
                OLED_RST_LOW();
            break;
        case U8X8_MSG_DELAY_MILLI:
            for (uint8_t i = 0; i < arg_int; i++) {
                _delay_ms(1);
            }
            break;
        case U8X8_MSG_DELAY_10MICRO:
            _delay_us(10);
            break;
            default:
            printf("gpio_cb default! msg: %d\n", msg);
        return 1;
    }
    return 1;
}

uint8_t oled_byte_cb(u8x8_t* u8x8, uint8_t msg, uint8_t arg_int, void* arg_ptr) {
    switch (msg){
        case U8X8_MSG_BYTE_INIT:
            spi_init();
            break;
        case U8X8_MSG_BYTE_SET_DC:
            if (arg_int)
                OLED_DC_HIGH();
            else
                OLED_DC_LOW();
            break;
        case U8X8_MSG_BYTE_START_TRANSFER:
            OLED_CS_LOW();
            break;
        case U8X8_MSG_BYTE_SEND:
            spi_send((uint8_t*)arg_ptr, arg_int);
            break;
        case U8X8_MSG_BYTE_END_TRANSFER:
            OLED_CS_HIGH();
            break;
            default:
            printf("byte_cb default! msg: %d\n", msg);
            return 1; 
        }
    return 1;
}