#include "display_manager.h"

#include "core/lv_obj.h"
#include "display/lv_display.h"
#include "misc/lv_types.h"
#include "my_guitar_fx_types.h"
#include "sdkconfig.h"
#include <stdint.h>
#include <string.h>

#include "display_effecter.h"
#include "display_widgets.h"
#include "display_menu.h"

lv_obj_t *tuner_container;
fx_t *g_fx_array;
size_t g_fx_array_length;
lv_obj_t *effecter_screen[CONFIG_MAX_FX_COUNT];
lv_obj_t *effecter_btn[CONFIG_MAX_FX_COUNT];

lv_obj_t *title_lbl;
lv_obj_t *menu_screen;
lv_obj_t *effecter_list;


void display_manager(lv_display_t *disp, fx_t fx_array[], size_t fx_array_length){
    g_fx_array = fx_array;
    g_fx_array_length = fx_array_length;

    lv_obj_t *header = create_header();
    create_effecter_screen(g_fx_array, g_fx_array_length);
    
    effecter_list = create_effecter_list(g_fx_array, g_fx_array_length);

    for(int i = 0; i < g_fx_array_length; i++){
        lv_obj_set_user_data(effecter_screen[i], effecter_list);
    }


    lv_obj_t *menu_buttons[] = {
        effecter_list,
    };
    size_t count = sizeof(menu_buttons) / sizeof(lv_obj_t *);

    menu_screen = create_menu_screen(menu_buttons, count);
    lv_obj_set_user_data(effecter_list, menu_screen);
    
    lv_screen_load(menu_screen);
}