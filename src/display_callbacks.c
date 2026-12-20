#include "display_callbacks.h"


#include "core/lv_obj.h"
#include "core/lv_obj_tree.h"
#include "display/lv_display.h"
#include "misc/lv_event.h"
#include "misc/lv_types.h"
#include <string.h>
#include "my_guitar_fx_types.h"
#include "esp_log.h"

extern lv_obj_t *tuner_container;
extern fx_t *g_fx_array;
extern size_t g_fx_array_length;
extern lv_obj_t *effecter_screen[CONFIG_MAX_FX_COUNT];
extern lv_obj_t *effecter_btn[CONFIG_MAX_FX_COUNT];

extern lv_obj_t *title_lbl;
extern lv_obj_t *menu_screen;
extern lv_obj_t *effecter_list;

static lv_obj_t *drag_item = NULL;
static int32_t drag_offset_y = 0;
static bool scroll_enabled = true;

static const char *TAG = "display_callbacks";


void fx_button_event_cb(lv_event_t *e){
    lv_event_code_t code = lv_event_get_code(e);

    if(code != LV_EVENT_CLICKED) return;

    lv_obj_t *clicked_btn = lv_event_get_current_target_obj(e);

    if(clicked_btn == NULL){
        ESP_LOGE(TAG, "clicked_btn is NULL");
        return;
    }

    const char *btn_name = lv_obj_get_name(clicked_btn);

    if(btn_name == NULL){
        ESP_LOGE(TAG, "clicked_btn's name is NULL");
        return;
    }
    
    lv_obj_t *screen = lv_display_get_screen_by_name(NULL, btn_name);
    if(screen == NULL){
        ESP_LOGE(TAG, "Screen not found:%s", btn_name);
        return;
    }

    lv_label_set_text(title_lbl, btn_name);
    lv_screen_load(screen);
}


void effecter_switch_cb(lv_event_t *e){
    lv_event_code_t code = lv_event_get_code(e);
    if(code != LV_EVENT_VALUE_CHANGED){
        return;
    }

    lv_obj_t *effecter_switch = lv_event_get_current_target_obj(e);

    lv_obj_t *fx_btn = lv_obj_get_parent(effecter_switch);
    fx_t *fx = lv_obj_get_user_data(fx_btn);
    if(fx == NULL){
        ESP_LOGE(TAG, "fx is NULL");
        return;
    }

    fx->enabled = lv_obj_has_state(effecter_switch, LV_STATE_CHECKED);
}


void back_button_event_cb(lv_event_t *e){
    lv_event_code_t code = lv_event_get_code(e);

    if(code != LV_EVENT_CLICKED){
        return;
    }

    lv_obj_t *btn = lv_event_get_current_target_obj(e);
    lv_obj_t *parent = lv_obj_get_parent(btn);
    lv_obj_t *prev_screen = lv_obj_get_user_data(parent);
    if(prev_screen == NULL){
        ESP_LOGE(TAG, "prev_screen is NULL");
        return;
    }

    if(!lv_obj_is_valid(prev_screen)){
        ESP_LOGE(TAG, "prev_screen is not valid");
        return;
    }

    lv_label_set_text(title_lbl, lv_obj_get_name(prev_screen));
    lv_screen_load(prev_screen);
}


void drag_event_cb(lv_event_t *e){
    lv_event_code_t code = lv_event_get_code(e);

    lv_obj_t *handle = lv_event_get_current_target_obj(e);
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

        // タッチ座標とアイテムの中心Y座標との差分
        drag_offset_y = point.y - (area.y1 + area.y2) / 2;

        scroll_enabled = lv_obj_has_flag(list, LV_OBJ_FLAG_SCROLLABLE);

        lv_obj_remove_flag(list, LV_OBJ_FLAG_SCROLLABLE);
    } else if(code == LV_EVENT_PRESSING){
        if(drag_item != item || indev == NULL) return;

        lv_indev_get_point(indev, &point);

        // 現在タッチされている座標のyから差分を引く
        int32_t y = point.y - drag_offset_y;
        int32_t index = lv_obj_get_index(item);
        int32_t count = lv_obj_get_child_count(list);

        for(int32_t i = 0; i < count; i++){
            if(i == index) continue;

            lv_obj_t *other = lv_obj_get_child(list, i);
            if(other == NULL){
                ESP_LOGE(TAG, "other is NULL");
                return;
            }

            lv_obj_get_coords(other, &area);

            int32_t center = (area.y1 + area.y2) / 2;

            // indexよりiが小さい、かつ、yがotherのセンターより小さい場合=>上へ移動
            // indexよりiが大きい、かつ、yがotherのセンターより大きいば良い=>下へ移動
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

        // fxの並べ替え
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


void menu_button_cb(lv_event_t *e){
    lv_event_code_t code = lv_event_get_code(e);
    if(code != LV_EVENT_CLICKED) return;

    lv_obj_t *btn = lv_event_get_current_target_obj(e);

    lv_obj_t *screen = (lv_obj_t *)lv_obj_get_user_data(btn);
    if(screen == NULL){
        ESP_LOGE(TAG, "screen is NULL");
        return;
    }

    lv_label_set_text(title_lbl, lv_obj_get_name(screen));
    lv_screen_load(screen);
}