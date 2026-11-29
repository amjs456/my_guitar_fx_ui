#include "display_manager.h"

#include "core/lv_group.h"
#include "core/lv_obj.h"
#include "core/lv_obj_event.h"
#include "core/lv_obj_pos.h"
#include "core/lv_obj_style.h"
#include "core/lv_obj_tree.h"
#include "display/lv_display.h"
#include "font/lv_font.h"
#include "freertos/idf_additions.h"
#include "freertos/projdefs.h"
#include "layouts/flex/lv_flex.h"
#include "lv_conf_internal.h"
#include "misc/lv_area.h"
#include "misc/lv_event.h"
#include "misc/lv_types.h"
#include "my_guitar_fx_types.h"
#include "portmacro.h"
#include "sdkconfig.h"
#include "widgets/button/lv_button.h"
#include "widgets/label/lv_label.h"
#include <stdint.h>
#include <string.h>

#include "tuner.h"
#include "widgets/list/lv_list.h"
#include "widgets/switch/lv_switch.h"

#define NAVBAR_HEIGHT_PCT 10
#define MAIN_CONTAINER_HEIGHT_PCT (100 - NAVBAR_HEIGHT_PCT)

#define BUTTON_WIDTH 150
#define BUTTON_HEIGHT 50

#define APP_NAME "MY GUITAR FX"

lv_obj_t *tuner_container;
size_t g_fx_array_length;
lv_obj_t *g_fx_ui_container[CONFIG_MAX_FX_COUNT];
lv_obj_t *fx_btn[CONFIG_MAX_FX_COUNT];

lv_obj_t *title_lbl;

static void fx_button_event_cb(lv_event_t *e){
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_CLICKED){
        lv_obj_t *clicked_btn = lv_event_get_target_obj(e);
        for(int i = 0; i < g_fx_array_length; i++){
            if(strcmp(lv_obj_get_name(g_fx_ui_container[i]) ,lv_obj_get_name(clicked_btn)) == 0){
                lv_obj_remove_flag(g_fx_ui_container[i], LV_OBJ_FLAG_HIDDEN);
                lv_label_set_text(title_lbl, lv_obj_get_name(clicked_btn));
                continue;
            }
        }
    }
}

static void effecter_switch_cb(lv_event_t *e){
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_VALUE_CHANGED){
        lv_obj_t *effecter_switch = lv_event_get_target_obj(e);
        bool enabled = lv_obj_has_state(effecter_switch, LV_STATE_CHECKED);
        fx_t *fx = (fx_t *)lv_event_get_user_data(e);
        fx->enabled = enabled;
    }
}


static void back_button_event_cb(lv_event_t *e){
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *btn = lv_event_get_target_obj(e);
    lv_obj_t *parent = lv_obj_get_parent(btn);
    if(code == LV_EVENT_CLICKED){
        lv_obj_add_flag(parent, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(title_lbl, APP_NAME);
    }
}

void display_manager(lv_display_t *disp, fx_t fx_array[], size_t fx_array_length){
    g_fx_array_length = fx_array_length; 
    lv_obj_t *fx_btn_lbl[fx_array_length];

    lv_obj_t *scr = lv_display_get_screen_active(disp);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(scr, LV_FLEX_FLOW_COLUMN);

    lv_obj_t *navbar_container = lv_obj_create(scr);
    lv_obj_set_style_pad_all(navbar_container, 0, 0);
    lv_obj_set_size(navbar_container, lv_pct(100), lv_pct(NAVBAR_HEIGHT_PCT));
    

    title_lbl = lv_label_create(navbar_container);
    lv_label_set_text(title_lbl, APP_NAME);


    lv_obj_t *main_container = lv_obj_create(scr);
    lv_obj_set_size(main_container, lv_pct(100), lv_pct(MAIN_CONTAINER_HEIGHT_PCT));
    lv_obj_set_style_pad_all(main_container, 0, 0);
    

    /*
    lv_obj_t *btn_container = lv_obj_create(main_container);
    lv_obj_set_flex_flow(btn_container, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_all(btn_container, 0, 0);
    lv_obj_set_size(btn_container, lv_pct(90), LV_SIZE_CONTENT);
    lv_obj_align(btn_container, LV_ALIGN_CENTER, 0, 0);
    */
    lv_obj_t *effect_list_container = lv_obj_create(main_container);
    lv_obj_set_style_pad_all(effect_list_container, 0, 0);
    lv_obj_set_size(effect_list_container, lv_pct(100), lv_pct(100));

    lv_obj_t *effect_list = lv_list_create(effect_list_container);
    lv_obj_set_size(effect_list, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(effect_list, 0, 0);

    for(int i = 0; i < fx_array_length; i++){
        g_fx_ui_container[i] = fx_array[i].fx_ui_func_ptr(main_container, fx_array[i].args);
        lv_obj_add_flag(g_fx_ui_container[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_pad_all(g_fx_ui_container[i], 0, 0);
        lv_obj_set_size(g_fx_ui_container[i], lv_pct(100), lv_pct(100));
    
        fx_btn[i] = lv_obj_create(effect_list);
        lv_obj_set_flex_flow(fx_btn[i], LV_FLEX_FLOW_ROW);
        lv_obj_t *effecter_switch = lv_switch_create(fx_btn[i]);
        lv_obj_set_size(effecter_switch, lv_pct(30), lv_pct(100));
        lv_obj_set_state(effecter_switch, LV_STATE_CHECKED, fx_array[i].enabled);
        lv_obj_add_event_cb(effecter_switch, effecter_switch_cb, LV_EVENT_VALUE_CHANGED, (void *)&fx_array[i]);
        fx_btn_lbl[i] = lv_label_create(fx_btn[i]);
        lv_label_set_text(fx_btn_lbl[i], lv_obj_get_name(g_fx_ui_container[i]));
        lv_obj_set_name(fx_btn[i], lv_obj_get_name(g_fx_ui_container[i]));
        lv_obj_set_size(fx_btn[i], BUTTON_WIDTH, BUTTON_HEIGHT);
        lv_obj_add_event_cb(fx_btn[i], fx_button_event_cb, LV_EVENT_CLICKED, NULL);
        lv_obj_t *back_btn  = lv_button_create(g_fx_ui_container[i]);
        lv_obj_t *back_lbl = lv_label_create(back_btn);
        lv_obj_center(back_lbl);
        lv_label_set_text(back_lbl, "Back");
        lv_obj_add_event_cb(back_btn, back_button_event_cb, LV_EVENT_CLICKED, NULL);
    }
}