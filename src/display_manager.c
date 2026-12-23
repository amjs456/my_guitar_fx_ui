#include "display_manager.h"

#include "core/lv_obj.h"
#include "display/lv_display.h"
#include "misc/lv_types.h"
#include "my_guitar_fx_types.h"
#include "sdkconfig.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "esp_err.h"
#include "esp_log.h"

#include "display_effecter.h"
#include "display_widgets.h"
#include "display_menu.h"

const static char *TAG = "display_manager";

fx_t *g_fx_array;
size_t g_fx_array_length;
lv_obj_t *effecter_screen[CONFIG_MAX_FX_COUNT];
lv_obj_t *effecter_btn[CONFIG_MAX_FX_COUNT];

lv_obj_t *title_lbl;
lv_obj_t *menu_screen;
lv_obj_t *effecter_list;

static lv_obj_t *original_screen = NULL;


esp_err_t display_manager_init(fx_t fx_array[], size_t fx_array_length){
    if(fx_array == NULL){
        ESP_LOGE(TAG, "fx_array is NULL");
        return ESP_ERR_INVALID_ARG;
    }
    if(fx_array_length == 0 || fx_array_length > CONFIG_MAX_FX_COUNT){
        ESP_LOGE(TAG, "fx_array_length is wrong");
        return ESP_ERR_INVALID_ARG;
    }

    original_screen = lv_screen_active();
    if(original_screen == NULL){
        ESP_LOGE(TAG, "original_screen is NULL");
        return ESP_ERR_INVALID_STATE;
    }

    g_fx_array = fx_array;
    g_fx_array_length = fx_array_length;

    lv_obj_t *header = create_header();
    if(header == NULL){
        ESP_LOGE(TAG, "header is NULL");
        return ESP_ERR_NO_MEM;
    }

    esp_err_t err = create_effecter_screen(g_fx_array, g_fx_array_length);
    if(err != ESP_OK){
        ESP_LOGE(TAG, "create_effecter_screen failed: %s", esp_err_to_name(err));
        return err;
    }
    
    effecter_list = create_effecter_list(g_fx_array, g_fx_array_length);
    if(effecter_list == NULL){
        ESP_LOGE(TAG, "effecter_list is NULL");
        return ESP_ERR_NO_MEM;
    }

    for(size_t i = 0; i < g_fx_array_length; i++){
        if(effecter_screen[i] == NULL){
            ESP_LOGE(TAG, "effecter_screen[%d] is NULL", i);
            return ESP_ERR_NO_MEM;
        }
        lv_obj_set_user_data(effecter_screen[i], effecter_list);
    }


    lv_obj_t *menu_list[] = {
        effecter_list,
    };
    size_t count = sizeof(menu_list) / sizeof(menu_list[0]);

    menu_screen = create_menu_screen(menu_list, count);
    if(menu_screen == NULL){
        ESP_LOGE(TAG, "create_menu_screen is NULL");
        return ESP_ERR_NO_MEM;
    }

    lv_obj_set_user_data(effecter_list, menu_screen);
    
    lv_screen_load(menu_screen);
    return ESP_OK;
}

static bool is_managed_screen_active(void){
    lv_obj_t *active_screen = lv_screen_active();
    if(active_screen == NULL){
        return false;
    }

    if(active_screen == menu_screen || active_screen == effecter_list){
        return true;
    }

    for(size_t i = 0; i < g_fx_array_length; i++){
        if(active_screen == effecter_screen[i]){
            return true;
        }
    }

    return false;
}

esp_err_t display_manager_deinit(void){
    if(is_managed_screen_active()){
        if(original_screen == NULL){
            ESP_LOGE(TAG, "original_screen is NULL");
            return ESP_ERR_INVALID_STATE;
        }
        lv_screen_load(original_screen);
    }

    esp_err_t err;

    if(menu_screen != NULL){
        lv_obj_delete(menu_screen);
        menu_screen = NULL;
    }

    if(effecter_list != NULL){
        err = delete_effecter_list(&effecter_list);
        if(err != ESP_OK){
            ESP_LOGE(TAG, "delete_effecter_list failed");
            return err;
        }
        effecter_list = NULL;
    }

    err = delete_effecter_screen();
    if(err != ESP_OK){
        ESP_LOGE(TAG, "delete_effecter_screen failed");
        return err;
    }

    err = delete_effecter_btn();
    if(err != ESP_OK){
        ESP_LOGE(TAG, "delete_effecter_btn failed");
        return err;
    }

    err = delete_header();
    if(err != ESP_OK){
        ESP_LOGE(TAG, "delete_header failed");
        return err;
    }

    g_fx_array = NULL;
    g_fx_array_length = 0;
    original_screen = NULL;
    
    return ESP_OK;
}