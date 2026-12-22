#include "display_effecter.h"

#include "core/lv_obj.h"
#include "core/lv_obj_tree.h"
#include "display/lv_display.h"
#include "esp_err.h"
#include "lvgl.h"
#include "misc/lv_types.h"
#include "my_guitar_fx_types.h"
#include "sdkconfig.h"
#include <stddef.h>

#define BUTTON_WIDTH 200
#define BUTTON_HEIGHT 50

#include "display_manager.h"
#include "display_callbacks.h"
#include "display_widgets.h"


extern lv_obj_t *effecter_screen[CONFIG_MAX_FX_COUNT];
extern lv_obj_t *effecter_btn[CONFIG_MAX_FX_COUNT];


lv_obj_t *create_effecter_btn(lv_obj_t *parent, fx_t fx_array[], int idx){
    if(parent == NULL || fx_array == NULL || idx < 0 || idx >= CONFIG_MAX_FX_COUNT || effecter_screen[idx] == NULL){
        return NULL;
    }

    lv_obj_t *btn = lv_obj_create(parent);
    if(btn == NULL){
        return NULL;
    }

    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW);

    lv_obj_t *effecter_switch = lv_switch_create(btn);
    if(effecter_switch == NULL){
        goto cleanup;
    }
    lv_obj_set_size(effecter_switch, lv_pct(20), lv_pct(100));
    lv_obj_set_state(effecter_switch, LV_STATE_CHECKED, fx_array[idx].enabled);
    lv_obj_add_event_cb(effecter_switch, effecter_switch_cb, LV_EVENT_VALUE_CHANGED, NULL);


    lv_obj_t *effecter_btn_lbl = lv_label_create(btn);
    if(effecter_btn_lbl == NULL){
        goto cleanup;
    }
    lv_label_set_text(effecter_btn_lbl, lv_obj_get_name(effecter_screen[idx]));
    lv_obj_set_name(btn, lv_obj_get_name(effecter_screen[idx]));
    lv_obj_set_size(btn, BUTTON_WIDTH, BUTTON_HEIGHT);
    lv_obj_add_event_cb(btn, fx_button_event_cb, LV_EVENT_CLICKED, NULL);


    lv_obj_t *drag_handle = lv_button_create(btn);
    if(drag_handle == NULL){
        goto cleanup;
    }
    lv_obj_set_size(drag_handle, lv_pct(20), lv_pct(100));
    lv_obj_add_flag(drag_handle, LV_OBJ_FLAG_PRESS_LOCK);
    lv_obj_remove_flag(drag_handle, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_obj_add_event_cb(drag_handle, drag_event_cb, LV_EVENT_ALL, NULL);

    lv_obj_set_user_data(btn, (void *)&fx_array[idx]);

    return btn;

cleanup:
    if(btn != NULL){
        lv_obj_delete(btn);
    }
    return NULL;
}


esp_err_t delete_effecter_btn(void){
    lv_obj_t *active_screen = lv_screen_active();

    for(size_t i = 0; i < CONFIG_MAX_FX_COUNT; i++){
        if(effecter_btn[i] != NULL && lv_obj_get_screen(effecter_btn[i]) == active_screen){
            return ESP_ERR_INVALID_STATE;
        }
    }

    for(size_t i = 0; i < CONFIG_MAX_FX_COUNT; i++){
        if(effecter_btn[i] != NULL){
            lv_obj_delete(effecter_btn[i]);
            effecter_btn[i] = NULL;
        }
    }
    return ESP_OK;
}

esp_err_t create_effecter_screen(fx_t fx_array[], size_t fx_array_length){
    if(fx_array == NULL || fx_array_length > CONFIG_MAX_FX_COUNT){
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t err;

    int i;
    for(i = 0; i < fx_array_length; i++){
        effecter_screen[i] = lv_obj_create(NULL);
        if(effecter_screen[i] == NULL){
            err = ESP_ERR_NO_MEM;
            goto cleanup;
        }

        lv_obj_null_on_delete(&effecter_screen[i]);

        if(fx_array[i].fx_ui_func_ptr == NULL || fx_array[i].fx_name == NULL){
            err = ESP_ERR_INVALID_ARG;
            goto cleanup;
        }

        fx_array[i].fx_ui_func_ptr(effecter_screen[i], fx_array[i].args);
        lv_obj_set_name(effecter_screen[i], fx_array[i].fx_name);
        lv_obj_set_flex_flow(effecter_screen[i], LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_all(effecter_screen[i], 0, 0);
        lv_obj_set_style_pad_top(effecter_screen[i], HEADER_HEIGHT, 0);
        lv_obj_set_size(effecter_screen[i], lv_pct(100), lv_pct(100));

        lv_obj_t *back_btn = create_back_btn(effecter_screen[i]);
        if(back_btn == NULL){
            err = ESP_ERR_NO_MEM;
            goto cleanup;
        }
    }
    return ESP_OK;

cleanup:
    for(int j = 0; j <= i; j++){
        if(effecter_screen[j] != NULL){
            lv_obj_delete(effecter_screen[j]);
            effecter_screen[j] = NULL;
        }
    }
    return err;
}


esp_err_t delete_effecter_screen(void){
    lv_obj_t *active_screen = lv_screen_active();

    for(size_t i = 0; i < CONFIG_MAX_FX_COUNT; i++){
        if(effecter_screen[i] != NULL && effecter_screen[i] == active_screen){
            return ESP_ERR_INVALID_STATE;
        }
    }

    for(size_t i = 0; i < CONFIG_MAX_FX_COUNT; i++){
        if(effecter_screen[i] != NULL){
            lv_obj_delete(effecter_screen[i]);
        }
    }
    return ESP_OK;
}


lv_obj_t *create_effecter_list(fx_t fx_array[], size_t fx_array_length){
    if(fx_array == NULL || fx_array_length > CONFIG_MAX_FX_COUNT){
        return NULL;
    }
    lv_obj_t *screen = lv_obj_create(NULL);
    if(screen == NULL){
        return NULL;
    }
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(screen, 0, 0);
    lv_obj_set_style_pad_top(screen, HEADER_HEIGHT + 10, 0);
    lv_obj_set_size(screen, lv_pct(100), lv_pct(100));

    lv_obj_set_name(screen, "Effects");

    lv_obj_t *effecter_list = lv_list_create(screen);
    if(effecter_list == NULL){
        goto cleanup;
    }
    lv_obj_set_size(effecter_list, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(effecter_list, 0, 0);
    lv_obj_set_flex_flow(effecter_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scroll_dir(effecter_list, LV_DIR_VER);

    for(int i = 0; i < fx_array_length; i++){
        effecter_btn[i] = create_effecter_btn(effecter_list, fx_array, i);
        if(effecter_btn[i] == NULL){
            goto cleanup;
        }
        lv_obj_null_on_delete(&effecter_btn[i]);
    }
    lv_obj_t *back_btn = create_back_btn(screen);
    if(back_btn == NULL){
        goto cleanup;
    }
    return screen;

cleanup:
    if(screen != NULL){
        lv_obj_delete(screen);
    }
    return NULL;
}

esp_err_t delete_effecter_list(lv_obj_t **screen){
    if(screen == NULL) return ESP_ERR_INVALID_ARG;
    if(*screen == NULL) return ESP_OK;

    lv_obj_t *active_screen = lv_screen_active();

    if(*screen == active_screen) return ESP_ERR_INVALID_STATE;

    lv_obj_delete(*screen);
    *screen = NULL;
    
    return ESP_OK;
}