#include "display_manager.h"

#include "core/lv_obj.h"
#include "core/lv_obj_event.h"
#include "core/lv_obj_pos.h"
#include "core/lv_obj_scroll.h"
#include "core/lv_obj_style.h"
#include "core/lv_obj_style_gen.h"
#include "core/lv_obj_tree.h"
#include "display/lv_display.h"
#include "indev/lv_indev.h"
#include "layouts/flex/lv_flex.h"
#include "misc/lv_area.h"
#include "misc/lv_event.h"
#include "misc/lv_types.h"
#include "my_guitar_fx_types.h"
#include "sdkconfig.h"
#include "widgets/button/lv_button.h"
#include "widgets/label/lv_label.h"
#include <stdint.h>
#include <string.h>

#include "widgets/list/lv_list.h"
#include "widgets/switch/lv_switch.h"

#define HEADER_HEIGHT 10

#define BUTTON_WIDTH 200
#define BUTTON_HEIGHT 50

#define APP_NAME "MY GUITAR FX"

lv_obj_t *tuner_container;
fx_t *g_fx_array;
size_t g_fx_array_length;
lv_obj_t *effecter_screen[CONFIG_MAX_FX_COUNT];
lv_obj_t *effecter_btn[CONFIG_MAX_FX_COUNT];

lv_obj_t *title_lbl;
lv_obj_t *menu_screen;
lv_obj_t *effecter_list;


static void fx_button_event_cb(lv_event_t *e){
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_CLICKED){
        lv_obj_t *clicked_btn = lv_event_get_target_obj(e);
        for(int i = 0; i < g_fx_array_length; i++){
            if(strcmp(lv_obj_get_name(effecter_screen[i]) ,lv_obj_get_name(clicked_btn)) == 0){
                lv_screen_load(effecter_screen[i]);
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
    if(code == LV_EVENT_CLICKED){
        lv_obj_t *btn = lv_event_get_target_obj(e);
        lv_obj_t *parent = lv_obj_get_parent(btn);
        lv_obj_t *prev_screen = lv_obj_get_user_data(parent);
        lv_screen_load(prev_screen);
        lv_label_set_text(title_lbl, lv_obj_get_name(prev_screen));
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

static lv_obj_t *create_header(){
    lv_obj_t *container = lv_obj_create(lv_layer_top());
    lv_obj_set_style_pad_all(container, 0, 0);
    lv_obj_set_size(container, lv_pct(100), lv_pct(HEADER_HEIGHT));
    lv_obj_set_style_radius(container, 0, 0);
    lv_obj_align(container, LV_ALIGN_TOP_MID, 0, 0);
    title_lbl = lv_label_create(container);
    lv_label_set_text(title_lbl, APP_NAME);
    return container;
}

static lv_obj_t *create_effecter_btn(lv_obj_t *parent, int idx){
    lv_obj_t *effecter_btn = lv_obj_create(parent);
    lv_obj_set_flex_flow(effecter_btn, LV_FLEX_FLOW_ROW);
    lv_obj_t *effecter_switch = lv_switch_create(effecter_btn);
    lv_obj_set_size(effecter_switch, lv_pct(20), lv_pct(100));
    lv_obj_set_state(effecter_switch, LV_STATE_CHECKED, g_fx_array[idx].enabled);
    lv_obj_add_event_cb(effecter_switch, effecter_switch_cb, LV_EVENT_VALUE_CHANGED, NULL);

    lv_obj_t *effecter_btn_lbl = lv_label_create(effecter_btn);
    lv_label_set_text(effecter_btn_lbl, lv_obj_get_name(effecter_screen[idx]));
    lv_obj_set_name(effecter_btn, lv_obj_get_name(effecter_screen[idx]));
    lv_obj_set_size(effecter_btn, BUTTON_WIDTH, BUTTON_HEIGHT);
    lv_obj_add_event_cb(effecter_btn, fx_button_event_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *drag_handle = lv_button_create(effecter_btn);
    lv_obj_set_size(drag_handle, lv_pct(20), lv_pct(100));
    lv_obj_add_flag(drag_handle, LV_OBJ_FLAG_PRESS_LOCK);
    lv_obj_remove_flag(drag_handle, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_obj_add_event_cb(drag_handle, drag_event_cb, LV_EVENT_ALL, NULL);

    lv_obj_set_user_data(effecter_btn, (void *)&g_fx_array[idx]);

    return effecter_btn;
}

static lv_obj_t *create_back_btn(lv_obj_t *parent){
    lv_obj_t *back_btn  = lv_button_create(parent);
    lv_obj_t *back_lbl = lv_label_create(back_btn);
    lv_obj_center(back_lbl);
    lv_label_set_text(back_lbl, "Back");
    lv_obj_add_event_cb(back_btn, back_button_event_cb, LV_EVENT_CLICKED, NULL);
    return back_btn;
}

static lv_obj_t *create_effecter_list(fx_t fx_array[], size_t fx_array_length){
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(screen, 0, 0);
    lv_obj_set_style_pad_top(screen, HEADER_HEIGHT + 10, 0);
    lv_obj_set_size(screen, lv_pct(100), lv_pct(100));

    lv_obj_set_name(screen, "Effects");

    lv_obj_t *effecter_list = lv_list_create(screen);
    lv_obj_set_size(effecter_list, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(effecter_list, 0, 0);
    lv_obj_set_flex_flow(effecter_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scroll_dir(effecter_list, LV_DIR_VER);

    for(int i = 0; i < fx_array_length; i++){
        effecter_btn[i] = create_effecter_btn(effecter_list, i);
    }
    lv_obj_t *back_btn = create_back_btn(screen);
    return screen;
}



static void menu_button_cb(lv_event_t *e){
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_CLICKED){
        lv_obj_t *btn = lv_event_get_target_obj(e);
        lv_obj_t *screen = (lv_obj_t *)lv_obj_get_user_data(btn);
        lv_label_set_text(title_lbl, lv_obj_get_name(screen));
        lv_screen_load(screen);
    }
}

static lv_obj_t *create_menu_screen(lv_obj_t *menu_buttons[], size_t count){
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_pad_all(screen, 0, 0);
    lv_obj_set_style_pad_top(screen, HEADER_HEIGHT + 10, 0);

    lv_obj_set_name(screen, APP_NAME);

    for(int i = 0; i < count; i++){
        lv_obj_t *btn = lv_obj_create(screen);
        lv_obj_t *btn_lbl = lv_label_create(btn);
        lv_label_set_text(btn_lbl, lv_obj_get_name(menu_buttons[i]));
        lv_obj_set_user_data(btn, menu_buttons[i]);
        lv_obj_add_event_cb(btn, menu_button_cb, LV_EVENT_CLICKED, NULL);
    }
    

    return screen;
}

static void create_effecter_screen(fx_t fx_array[], size_t fx_array_length){
    for(int i = 0; i < fx_array_length; i++){
        effecter_screen[i] = lv_obj_create(NULL);
        fx_array[i].fx_ui_func_ptr(effecter_screen[i], fx_array[i].args);
        lv_obj_set_name(effecter_screen[i], fx_array[i].fx_name);
        lv_obj_set_flex_flow(effecter_screen[i], LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_all(effecter_screen[i], 0, 0);
        lv_obj_set_style_pad_top(effecter_screen[i], HEADER_HEIGHT, 0);
        lv_obj_set_size(effecter_screen[i], lv_pct(100), lv_pct(100));
        lv_obj_t *back_btn = create_back_btn(effecter_screen[i]);
    }
}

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