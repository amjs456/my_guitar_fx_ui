#include "slider.h"

#include "core/lv_obj_event.h"
#include "core/lv_obj_pos.h"
#include "core/lv_obj_tree.h"
#include "layouts/flex/lv_flex.h"
#include "misc/lv_area.h"
#include "misc/lv_event.h"
#include "misc/lv_types.h"
#include "my_guitar_fx_ui_types.h"
#include "esp_log.h"
#include "widgets/label/lv_label.h"
#include "widgets/slider/lv_slider.h"

#include <stdio.h>

#define VALUE_STR_LENGTH 4

static const char *TAG = "slider";

typedef struct {
    int *value;
    lv_obj_t *value_label;
} slider_event_cb_user_data_t;

static void slider_event_cb(lv_event_t *e){
    lv_event_code_t code = lv_event_get_code(e);
    slider_event_cb_user_data_t *user_data = lv_event_get_user_data(e);
    

    if(code == LV_EVENT_DELETE){
        lv_free(user_data);
        return;
    }

    if(code != LV_EVENT_VALUE_CHANGED){
        return;
    }

    if(user_data == NULL || user_data->value == NULL || user_data->value_label == NULL){
        ESP_LOGE(TAG, "Invalid slider_event_cb_user_data");
        return;
    }

    lv_obj_t *slider = lv_event_get_current_target(e);
    int value = (int)lv_slider_get_value(slider);

    *user_data->value = value;
    lv_label_set_text_fmt(user_data->value_label, "%d", value);
}


lv_obj_t *create_slider(lv_obj_t *parent, slider_config_t *configs, size_t config_count){
    if(parent == NULL){
        ESP_LOGE(TAG, "parent is NULL");
        return NULL;
    }

    if(configs == NULL || config_count == 0){
        ESP_LOGE(TAG, "Invalid slier config");
        return NULL;
    }

    lv_obj_t *container = lv_obj_create(parent);
    if(container == NULL){
        ESP_LOGE(TAG, "container is NULL");
        return NULL;
    }
    lv_obj_set_flex_flow(container, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_size(container, lv_pct(100), LV_SIZE_CONTENT);

    for(size_t i = 0; i < config_count; i++){
        const slider_config_t *config = &configs[i];
        if(
            config->min >= config->max ||
            config->title == NULL ||
            config->unit == NULL ||
            config->value == NULL
        ){
            ESP_LOGE(TAG, "Invalid config");
            goto cleanup;
        }

        lv_obj_t *row = lv_obj_create(container);
        if(row == NULL){
            ESP_LOGE(TAG, "row is NULL");
            goto cleanup;
        }

        lv_obj_set_style_pad_all(row, 2, 0);
        lv_obj_set_size(row, lv_pct(100), 65);
        lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);

        lv_obj_t *title_label = lv_label_create(row);
        if(title_label == NULL){
            ESP_LOGE(TAG, "title_label is NULL");
            goto cleanup;
        }
        lv_label_set_text(title_label, config->title);
        lv_obj_align(title_label, LV_ALIGN_TOP_LEFT, 0, 0);

        lv_obj_t *value_container = lv_obj_create(row);
        if(value_container == NULL){
            ESP_LOGE(TAG, "value_container is NULL");
            goto cleanup;
        }

        
        lv_obj_set_style_pad_all(value_container, 0, 0);
        lv_obj_align(value_container, LV_ALIGN_TOP_RIGHT, 0, 0);
        lv_obj_set_size(value_container, lv_pct(20), lv_pct(50));

        lv_obj_t *value_label = lv_label_create(value_container);
        if(value_label == NULL){
            ESP_LOGE(TAG, "value_lable is NULL");
            goto cleanup;
        }
        lv_obj_align(value_label, LV_ALIGN_LEFT_MID, 0, 0);


        lv_obj_t *unit_label = lv_label_create(value_container);
        if(unit_label == NULL){
            ESP_LOGE(TAG, "unit_label is NULL");
            goto cleanup;
        }

        lv_label_set_text(unit_label, config->unit);
        lv_obj_align(unit_label, LV_ALIGN_RIGHT_MID, 0, 0);


        lv_obj_t *slider = lv_slider_create(row);
        if(slider == NULL){
            ESP_LOGE(TAG, "slier is NULL");
            goto cleanup;
        }

        lv_obj_set_width(slider, lv_pct(85));
        lv_obj_align(slider, LV_ALIGN_BOTTOM_MID, 0, -2);

        lv_slider_set_range(slider, config->min, config->max);
        lv_slider_set_value(slider, *config->value, LV_ANIM_OFF);

        *config->value = (int)lv_slider_get_value(slider);
        lv_label_set_text_fmt(value_label, "%d", *config->value);

        slider_event_cb_user_data_t *slider_event_cb_user_data = lv_malloc(sizeof(slider_event_cb_user_data_t));
        if(slider_event_cb_user_data == NULL){
            ESP_LOGE(TAG, "slider_event_cb_user_data is NULL");
            goto cleanup;
        }

        slider_event_cb_user_data->value = config->value;
        slider_event_cb_user_data->value_label = value_label;
        if(lv_obj_add_event_cb(
            slider,
            slider_event_cb,
            LV_EVENT_ALL,
            slider_event_cb_user_data
        ) == NULL){
            lv_free(slider_event_cb_user_data);
            ESP_LOGE(TAG, "Add event cb failed");
            goto cleanup;
        }
    }

    return container;

cleanup:
    lv_obj_delete(container);
    return NULL;
}