#include "display_menu.h"

#include "layouts/flex/lv_flex.h"
#include "lvgl.h"
#include "esp_log.h"

#include "display_manager.h"
#include "display_callbacks.h"
#include <stddef.h>

static const char *TAG = "display_menu";

lv_obj_t *create_menu_screen(lv_obj_t *menu_list[], size_t count){
    if(menu_list == NULL){
        ESP_LOGE(TAG, "menu_list is NULL");
        return NULL;
    }

    lv_obj_t *screen = lv_obj_create(NULL);
    if(screen == NULL){
        ESP_LOGE(TAG, "screen is NULL");
        return NULL;
    }

    lv_obj_set_style_pad_all(screen, 0, 0);
    lv_obj_set_style_pad_top(screen, HEADER_HEIGHT + 10, 0);

    lv_obj_set_name(screen, APP_NAME);
    
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(screen, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    for(size_t i = 0; i < count; i++){
        if(menu_list[i] == NULL){
            ESP_LOGE(TAG, "menu_list[%zu] is NULL", i);
            goto cleanup;
        }

        lv_obj_t *target_screen = menu_list[i];

        lv_obj_t *btn = lv_button_create(screen);
        if(btn == NULL){
            ESP_LOGE(TAG, "btn is NULL");
            goto cleanup;
        }

        lv_obj_set_size(btn, LV_PCT(90), 50);

        lv_obj_t *btn_lbl = lv_label_create(btn);
        if(btn_lbl == NULL){
            ESP_LOGE(TAG, "btn_lbl is NULL");
            goto cleanup;
        }
        lv_obj_center(btn_lbl);

        lv_label_set_text(btn_lbl, lv_obj_get_name(target_screen));
        lv_obj_set_user_data(btn, target_screen);
        lv_obj_add_event_cb(btn, menu_button_cb, LV_EVENT_CLICKED, NULL);
    }

    return screen;

cleanup:
    lv_obj_delete(screen);
    return NULL;
}