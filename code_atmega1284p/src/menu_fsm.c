//tillståndsmaskiner, hanterar inputs och styr vad som sedan ska ritas ut på oled.

#include <avr/io.h>
#include "stdout_config.h"
#include "oled.h"
#include "adc.h"
#include "global_variables.h"


//kollar efter knapptryck och ställer in skärm därefter. (ritas inte upp på display här).
void handle_menu_selection(ScreenSelection screen_selection, ScreenState *screen_state, uint8_t animation_direction){

    //vänster knapptryck
    if(JOYSTICK_BTN_1_PRESSED)
    {
        //hanterar vänster knapptryck vid hemskärmen.
        if(*screen_state == SCREEN_HOME){
            if(animation_direction == IDLE) //reagera bara när ikonerna inte spelar en animation just nu.
            {  
                if(screen_selection == RACE_SELECTED)
                {
                    *screen_state = SCREEN_RACE;
                }
                else if(screen_selection == OPTNS_SELECTED)
                {
                    *screen_state = SCREEN_OPTNS;
                }
                else if(screen_selection == HELP_SELECTED)
                {
                    *screen_state = SCREEN_HELP;
                }
            }
        }

        //hanterar vänster knapptryck vid optns-skärmen.
        else if(*screen_state == SCREEN_OPTNS){

        }

        //hanterar vänster knapptryck vid optns-skärmen.
        else if(*screen_state == SCREEN_HELP){

        }
    }

    //höger knapptryck
    if(JOYSTICK_BTN_2_PRESSED)
    {
        //hanterar höger knapptryck vid hemskärmen.
        if(*screen_state == SCREEN_HOME){
            //gör inget
        }

        //hanterar höger knapptryck vid optns-skärmen.
        else if(*screen_state == SCREEN_OPTNS){
            *screen_state = SCREEN_HOME;
        }

        //hanterar höger knapptryck vid help-skärmen.
        else if(*screen_state == SCREEN_HELP){
            *screen_state = SCREEN_HOME;
        }
    }
}

//kollar efter joystick-input och ställer in ikon därefter.
void handle_home_icons_animations(uint8_t joystick_direction, ScreenSelection *screen_selection, uint8_t *frame, uint8_t *animation_direction){
    static uint8_t frame_count = 0;
    static uint8_t joystick_has_been_released = 1;

    if(*animation_direction == IDLE){ //kolla bara ny input om ingen animation körs. (så den inte plockar upp flera inputs medan animation redan snurrar).
        *animation_direction = joystick_direction;
    }

    if(*animation_direction == RIGHT){ //animation: slidea ett steg höger i menyn (ett steg består av 2 frames).
        
        *frame = (*frame + 1) % 6; //ser till loop mellan 0-5.
        frame_count++;

    }else if(*animation_direction == LEFT){ //animation: slidea ett steg vänster i menyn.
        
        if(*frame == 0) *frame = 6; //ser till loop mellan 0-5.
        (*frame)--;
        frame_count++;
    }

    if(frame_count >= 2){ //här har den stegat 2 frames klart. uppdatera menyval.

        if(*frame == 0) *screen_selection = RACE_SELECTED;
        if(*frame == 2) *screen_selection = OPTNS_SELECTED;
        if(*frame == 4) *screen_selection = HELP_SELECTED;

        frame_count = 0;
        *animation_direction = IDLE;
        joystick_has_been_released = 0;
    }

}