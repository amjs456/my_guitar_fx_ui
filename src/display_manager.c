#include "display_manager.h"

#include "core/lv_group.h"
#include "core/lv_obj.h"
#include "core/lv_obj_event.h"
#include "core/lv_obj_pos.h"
#include "core/lv_obj_scroll.h"
#include "core/lv_obj_style.h"
#include "core/lv_obj_tree.h"
#include "display/lv_display.h"
#include "font/lv_font.h"
#include "freertos/idf_additions.h"
#include "freertos/projdefs.h"
#include "indev/lv_indev.h"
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

#define BUTTON_WIDTH 200
#define BUTTON_HEIGHT 50

#define APP_NAME "MY GUITAR FX"

lv_obj_t *tuner_container;
fx_t *g_fx_array;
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
        lv_obj_t *fx_btn = lv_obj_get_parent(effecter_switch);
        fx_t *fx = lv_obj_get_user_data(fx_btn);
        bool enabled = lv_obj_has_state(effecter_switch, LV_STATE_CHECKED);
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

static lv_obj_t *drag_item = NULL;
static int32_t drag_offset_y;
static bool scroll_enabled;

static void drag_event_cb(lv_event_t *e){
    lv_event_code_t code = lv_event_get_code(e);

    lv_obj_t *handle = lv_event_get_target_obj(e);
    lv_obj_t *item = lv_obj_get_parent(handle);
    lv_obj_t *list = lv_obj_get_parent(item);

    lv_indev_t *indev = lv_indev_active();
    lv_point_t point;
    lv_area_t area;

    if(code == LV_EVENT_PRESSED){
        if(indev == NULL) return;

        drag_item = item;

        lv_indev_get_point(indev, &point);
        lv_obj_get_coords(item, &area);

        drag_offset_y = point.y - (area.y1 + area.y2) / 2;

        scroll_enabled = lv_obj_has_flag(list, LV_OBJ_FLAG_SCROLLABLE);

        lv_obj_remove_flag(list, LV_OBJ_FLAG_SCROLLABLE);
    } else if(code == LV_EVENT_PRESSING){
        if(drag_item != item || indev == NULL) return;

        lv_indev_get_point(indev, &point);

        int32_t y = point.y - drag_offset_y;
        int32_t index = lv_obj_get_index(item);
        int32_t count = lv_obj_get_child_count(list);

        for(int32_t i = 0; i < count; i++){
            if(i == index) continue;

            lv_obj_t *other = lv_obj_get_child(list, i);

            lv_obj_get_coords(other, &area);

            int32_t center = (area.y1 + area.y2) / 2;

            if((i < index && y < center ) || (i > index && y > center)){
                lv_obj_move_to_index(item, i);
                lv_obj_update_layout(list);
                break;
            }
        }
    } else if(code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST){
        if(drag_item != item) return;

        drag_item = NULL;

        if(scroll_enabled){
            lv_obj_add_flag(list, LV_OBJ_FLAG_SCROLLABLE);
        }

        int32_t count = lv_obj_get_child_count(list);

        fx_t temp[count];
        for(int i = 0; i < count; i++){
            lv_obj_t *current_item = lv_obj_get_child(list, i);
            fx_t *fx = (fx_t *)lv_obj_get_user_data(current_item);
            temp[i] = *fx;
        }

        for(int i = 0; i < count; i++){
            g_fx_array[i] = temp[i];
            lv_obj_t *current_item = lv_obj_get_child(list, i);
            lv_obj_set_user_data(current_item, (void *)&g_fx_array[i]);
        }
    } 
}

void display_manager(lv_display_t *disp, fx_t fx_array[], size_t fx_array_length){
    g_fx_array = fx_array;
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
    
    lv_obj_t *effect_list_container = lv_obj_create(main_container);
    lv_obj_set_style_pad_all(effect_list_container, 0, 0);
    lv_obj_set_size(effect_list_container, lv_pct(100), lv_pct(100));

    lv_obj_t *effect_list = lv_list_create(effect_list_container);
    lv_obj_set_size(effect_list, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(effect_list, 0, 0);
    lv_obj_set_flex_flow(effect_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scroll_dir(effect_list, LV_DIR_VER);

    for(int i = 0; i < fx_array_length; i++){
        g_fx_ui_container[i] = fx_array[i].fx_ui_func_ptr(main_container, fx_array[i].args);
        lv_obj_add_flag(g_fx_ui_container[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_pad_all(g_fx_ui_container[i], 0, 0);
        lv_obj_set_size(g_fx_ui_container[i], lv_pct(100), lv_pct(100));
    
        fx_btn[i] = lv_obj_create(effect_list);
        lv_obj_set_flex_flow(fx_btn[i], LV_FLEX_FLOW_ROW);
        lv_obj_t *effecter_switch = lv_switch_create(fx_btn[i]);
        lv_obj_set_size(effecter_switch, lv_pct(20), lv_pct(100));
        lv_obj_set_state(effecter_switch, LV_STATE_CHECKED, fx_array[i].enabled);
        lv_obj_add_event_cb(effecter_switch, effecter_switch_cb, LV_EVENT_VALUE_CHANGED, NULL);

        fx_btn_lbl[i] = lv_label_create(fx_btn[i]);
        lv_label_set_text(fx_btn_lbl[i], lv_obj_get_name(g_fx_ui_container[i]));
        lv_obj_set_name(fx_btn[i], lv_obj_get_name(g_fx_ui_container[i]));
        lv_obj_set_size(fx_btn[i], BUTTON_WIDTH, BUTTON_HEIGHT);
        lv_obj_add_event_cb(fx_btn[i], fx_button_event_cb, LV_EVENT_CLICKED, NULL);

        lv_obj_t *drag_handle = lv_button_create(fx_btn[i]);
        lv_obj_set_size(drag_handle, lv_pct(20), lv_pct(100));
        lv_obj_add_flag(drag_handle, LV_OBJ_FLAG_PRESS_LOCK);
        lv_obj_remove_flag(drag_handle, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_EVENT_BUBBLE);
        lv_obj_add_event_cb(drag_handle, drag_event_cb, LV_EVENT_ALL, NULL);

        lv_obj_set_user_data(fx_btn[i], (void *)&fx_array[i]);

        lv_obj_t *back_btn  = lv_button_create(g_fx_ui_container[i]);
        lv_obj_t *back_lbl = lv_label_create(back_btn);
        lv_obj_center(back_lbl);
        lv_label_set_text(back_lbl, "Back");
        lv_obj_add_event_cb(back_btn, back_button_event_cb, LV_EVENT_CLICKED, NULL);
    }
}