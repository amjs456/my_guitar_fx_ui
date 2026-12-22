#include "display_widgets.h"

#include "core/lv_obj.h"
#include "lvgl.h"
#include "esp_log.h"

#include "display_manager.h"
#include "display_callbacks.h"

static const char *TAG = "display_widgets";

extern lv_obj_t *title_lbl;
static lv_obj_t *header;


lv_obj_t *create_header(){
    header = lv_obj_create(lv_layer_top());
    if(header == NULL){
        ESP_LOGE(TAG, "header is NULL");
        return NULL;
    }

    lv_obj_null_on_delete(&header);
    lv_obj_set_style_pad_all(header, 0, 0);
    lv_obj_set_size(header, lv_pct(100), lv_pct(HEADER_HEIGHT));
    lv_obj_set_style_radius(header, 0, 0);
    lv_obj_align(header, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_clear_flag(header, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_border_width(header, 0, 0);

    title_lbl = lv_label_create(header);

    if(title_lbl == NULL){
        ESP_LOGE(TAG, "title_lbl is NULL");
        lv_obj_delete(header);
        return NULL;
    }

    lv_obj_null_on_delete(&title_lbl);

    lv_label_set_text(title_lbl, APP_NAME);
    return header;
}

esp_err_t delete_header(void){
    if(header != NULL){
        lv_obj_delete(header);
    }
    return ESP_OK;
}


lv_obj_t *create_back_btn(lv_obj_t *parent){
    if(parent == NULL){
        ESP_LOGE(TAG, "parent is NULL");
        return NULL;
    }

    lv_obj_t *back_btn  = lv_button_create(parent);
    if(back_btn == NULL){
        ESP_LOGE(TAG, "back_btn is NULL");
        return NULL;
    }

    lv_obj_t *back_lbl = lv_label_create(back_btn);
    if(back_lbl == NULL){
        ESP_LOGE(TAG, "back_lbl is NULL");
        lv_obj_delete(back_btn);
        return NULL;
    }

    lv_obj_center(back_lbl);
    lv_label_set_text(back_lbl, "Back");
    lv_obj_add_event_cb(back_btn, back_button_event_cb, LV_EVENT_CLICKED, NULL);

    return back_btn;
}