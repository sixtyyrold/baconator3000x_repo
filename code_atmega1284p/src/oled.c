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

//main oled display-loop: hanterar allt displayen visar.
void oled_draw_screen(u8g2_t *u8g2,char recieved_command[MSG_BUFLEN],ScreenState screen_state, OptnSelection optn_selection, CarSelection car_selection, uint8_t frame,uint8_t adc_debug_mode,uint8_t top_panel_mode,uint8_t wifi_optn){

    u8g2_ClearBuffer(u8g2); //rensa gamla pixlarna.

    //ritar vald skärm.
    switch (screen_state){
        case SCREEN_HOME:
            oled_draw_home_screen(u8g2, frame); //ritar ut allt på hemskärmen (exakt vad som ritas bestäms av anropen ovan.)
            break;
        case SCREEN_RACE:
            oled_draw_race_screen(u8g2, recieved_command);
            break;
        case SCREEN_OPTNS:
            oled_draw_optns_screen(u8g2, optn_selection, adc_debug_mode, top_panel_mode, wifi_optn);
            break;
        case SCREEN_CAR_SELECT:
            oled_draw_car_select_screen(u8g2, car_selection);
            break;
        case SCREEN_EXIT:
            //exit!
            break;
        default:
            break;
    }
    //ritar upp topp-panelen, om det är aktiverat.
    if(top_panel_mode == 1){
        oled_draw_top_panel(u8g2, adc_debug_mode, wifi_optn);
    }
    oled_printf(u8g2, 0, 22, "Esp: %s", recieved_command);
    u8g2_SendBuffer(u8g2); //uppdatera displayen med nya pixlarna.
}

void oled_draw_car_select_screen(u8g2_t *u8g2, CarSelection car_selection){
    const char online[7] = "ONLINE";
    const char offline[8] = "OFFLINE";

    oled_printf(u8g2, 0, 32, "Car 1: %s", car_online_status[0] ? online : offline);
    oled_printf(u8g2, 0, 42, "Car 2: %s", car_online_status[1] ? online : offline);
    oled_printf(u8g2, 0, 52, "Car 3: %s", car_online_status[2] ? online : offline);

}

void oled_draw_optns_screen(u8g2_t *u8g2, OptnSelection optn_selection, uint8_t adc_debug_mode_optn, uint8_t top_panel_optn, uint8_t wifi_optn){
    const char on[3] = "ON";
    const char off[4] = "OFF";

    u8g2_DrawStr(u8g2, 0, 23, "Optns:");
    u8g2_SetFont(u8g2, U8G2_OPTNS_FONT);

    //ritar markeringen för vald rad
    switch (optn_selection){
        case OPTN1_SELECTED:
            u8g2_DrawXBM(u8g2, 0, 26, 128, 9, optn_selection_bitmap);
            break;
        case OPTN2_SELECTED:
            u8g2_DrawXBM(u8g2, 0, 38, 128, 9, optn_selection_bitmap);
            break;
        case OPTN3_SELECTED:
            u8g2_DrawXBM(u8g2, 0, 50, 128, 9, optn_selection_bitmap);
            break;
        default:
            break;
    }

    u8g2_DrawStr(u8g2, 3, 33, "ADC Debug");
    u8g2_DrawStr(u8g2, 90, 33, adc_debug_mode_optn ? on : off);
    u8g2_DrawStr(u8g2, 3, 45, "Top panel");
    u8g2_DrawStr(u8g2, 90, 45, top_panel_optn ? on : off);
    u8g2_DrawStr(u8g2, 3, 57, "Wi-Fi");
    u8g2_DrawStr(u8g2, 90, 57, wifi_optn ? on : off);

    u8g2_SetFont(u8g2, U8G2_MAIN_FONT);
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
    if(frame >= 0 && frame <= 1){
        u8g2_DrawStr(u8g2, 54, 51, "Race");
    }else if(frame >= 2 && frame <= 3){
        u8g2_DrawStr(u8g2, 54, 51, "Car sel");
    }else if(frame >= 3 && frame <= 4){
        u8g2_DrawStr(u8g2, 49, 51, "Optns");
    }else{
        u8g2_DrawStr(u8g2, 49, 51, "Exit");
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

void oled_draw_top_panel(u8g2_t *u8g2, uint8_t adc_debug_mode, uint8_t wifi_optn){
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

    if(battery_status == BATTERY_FULL){ //rita batteristatus.
    u8g2_DrawXBM(u8g2, 93, 0, 7, 11, battery_full); 
    }else if(battery_status == BATTERY_HALF){
        u8g2_DrawXBM(u8g2, 93, 0, 7, 11, battery_angry);
    }else if(battery_status == BATTERY_QUARTER){
        u8g2_DrawXBM(u8g2, 93, 0, 7, 11, battery_sad); 
    }else if(battery_status == BATTERY_EMPTY){
        u8g2_DrawXBM(u8g2, 93, 0, 7, 11, battery_dead); 
    }else if(battery_status == BATTERY_CHARGING){
        u8g2_DrawXBM(u8g2, 93, 0, 7, 11, battery_full);
    }else{
        u8g2_DrawXBM(u8g2, 93, 0, 7, 11, battery_sad); // default/unknown.
    }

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