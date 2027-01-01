//tillståndsmaskiner, hanterar inputs och styr vad som sedan ska ritas ut på oled.

#include <avr/io.h>
#include "stdout_config.h"
#include "oled.h"
#include "adc.h"
#include "global_variables.h"

//kollar efter knapptryck och ställer in skärm därefter. (ritas inte upp på display här).
void handle_menu_selection(ScreenSelection screen_selection, CarSelection car_selection, uint8_t animation_direction, uint8_t wifi_optn){

    //vänster knapptryck
    if(JOYSTICK_BTN_1_PRESSED){
        //hanterar vänster knapptryck vid hemskärmen.
        if(screen_state == SCREEN_HOME){
            if(animation_direction == IDLE) //reagera bara när ikonerna inte spelar en animation just nu.
            {
                if(screen_selection == RACE_SELECTED)
                {
                    screen_state = SCREEN_RACE;
                    if(wifi_status != WIFI_CONNECTED && wifi_optn == 1) wifi_connect_request = 1; //anslut till wi-fi.
                    wifi_timeout_milliseconds = 0;
                    top_panel_mode = 1;
                }
                else if(screen_selection == OPTNS_SELECTED)
                {
                    screen_state = SCREEN_OPTNS;
                }
                else if(screen_selection == CAR_SELECT_SELECTED)
                {
                    screen_state = SCREEN_CAR_SELECT;
                    if(wifi_status != WIFI_CONNECTED && wifi_optn == 1) wifi_connect_request = 1; //anslut till wi-fi.
                    wifi_timeout_milliseconds = 0;
                    top_panel_mode = 1;
                }
                else if(screen_selection == EXIT_SELECTED)
                {
                    screen_state = SCREEN_EXIT;
                }
            }
        }
    }

    //höger knapptryck
    if(JOYSTICK_BTN_2_PRESSED){

        if(screen_state == SCREEN_CAR_SELECT){ //vid car-select sparar höger knapp värdet innan den går tbx till hemskärmen.
            car_topic_change_request[car_selection] = 1;
        }

        if(screen_state != SCREEN_HOME){
            wifi_timeout_milliseconds = 0; //när man går tbx till hemskärm nollställs wi-fi räknaren och den börjar räkna.
            top_panel_mode = 1;
        }

        screen_state = SCREEN_HOME; //går till hemskärm.
    }
}

//hanterar joystick-input i optns-skärmen och uppdaterar markerat val / inställningar.
void handle_optns_selection(uint8_t joystick_direction_x, uint8_t joystick_direction_y, OptnSelection *optn_selection, uint8_t *adc_debug_mode_optn, uint8_t *wifi_optn){

    //stega upp/ner mellan raderna
    if(joystick_direction_y == DOWN && *optn_selection < OPTN3_SELECTED){
        (*optn_selection)++;
    }else if(joystick_direction_y == UP && *optn_selection > OPTN1_SELECTED){
        (*optn_selection)--;
    }

    //toggla markerad inställning vid x-puls
    if(joystick_direction_x != IDLE){
        switch (*optn_selection){
            case OPTN1_SELECTED:
                if(joystick_direction_x == RIGHT){
                    *adc_debug_mode_optn = ( ((*adc_debug_mode_optn) + 1) % 3); //ett steg höger.
                }else if(joystick_direction_x == LEFT){
                    *adc_debug_mode_optn = ( ((*adc_debug_mode_optn) + 2) % 3); //ett steg vänster.
                }
                break;
            case OPTN2_SELECTED:
                top_panel_mode = !top_panel_mode;
                break;
            case OPTN3_SELECTED:
                *wifi_optn = !*wifi_optn;
                (*wifi_optn) ? (wifi_connect_request = 1) : (wifi_shutdown_request = 1);
                break;
            default:
                break;
        }
    }
}

//kollar efter joystick-input och ställer in ikon därefter.
void handle_home_icons_animations(uint8_t *joystick_direction_x_buffer, ScreenSelection *screen_selection, uint8_t *frame, uint8_t *animation_direction){
    static uint8_t frame_count = 0;

    if(*animation_direction == IDLE){ //kolla bara ny input om ingen animation körs. (så den inte plockar upp flera inputs medan animation redan snurrar).
        *animation_direction = *joystick_direction_x_buffer;
        *joystick_direction_x_buffer = IDLE;
    }

    if(*animation_direction == RIGHT){ //animation: slidea ett steg höger i menyn (ett steg består av 2 frames).
        
        *frame = (*frame + 1) % 8; //ser till loop mellan 0-5.
        frame_count++;

    }else if(*animation_direction == LEFT){ //animation: slidea ett steg vänster i menyn.
        
        if(*frame == 0) *frame = 8; //ser till loop mellan 0-5.
        (*frame)--;
        frame_count++;
    }

    if(frame_count >= 2){ //här har den stegat 2 frames klart. uppdatera menyval.

        if(*frame == 0) *screen_selection = RACE_SELECTED;
        if(*frame == 2) *screen_selection = CAR_SELECT_SELECTED;
        if(*frame == 4) *screen_selection = OPTNS_SELECTED;
        if(*frame == 6) *screen_selection = EXIT_SELECTED;

        frame_count = 0;
        *animation_direction = IDLE;
    }
}

void handle_car_selection(uint8_t joystick_direction_x, CarSelection *car_selection){

    if(joystick_direction_x == RIGHT){
        (*car_selection = (uint8_t)(*car_selection + 1) % 3);
    }else if(joystick_direction_x == LEFT){
        (*car_selection = (uint8_t)(*car_selection + 2) % 3); //pga modulus 3 så blir +2 samma som att ta -1. 
    }
}