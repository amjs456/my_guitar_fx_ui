#include "my_guitar_fx_ui.h"

#include "display_manager.h"

#include "esp_err.h"
#include "esp_log.h"
#include "my_ili9341_lvgl.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"
#include "sys/lock.h"

static const char *TAG = "my_guitar_fx_display";

static lv_display_t *display = NULL;
static bool manager_cleanup_required = false;

esp_err_t my_guitar_fx_display_init(fx_t fx_array[], size_t fx_array_length){
    if(fx_array == NULL || fx_array_length == 0 || fx_array_length > CONFIG_MAX_FX_COUNT){
        return ESP_ERR_INVALID_ARG;
    }

    if(display != NULL || manager_cleanup_required){
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t inner_err;

    esp_err_t err = my_ili9341_lvgl_init(&display);
    if(err != ESP_OK){
        ESP_LOGE(TAG, "my_ili9341_lvgl_init failed: %s", esp_err_to_name(err));
        return err;
    }

    _lock_acquire(&lvgl_api_lock);

    manager_cleanup_required = true;
    err = display_manager_init(fx_array, fx_array_length);
    _lock_release(&lvgl_api_lock);

    if(err != ESP_OK){
        ESP_LOGE(TAG, "display_manager_init failed: %s", esp_err_to_name(err));
        esp_err_t inner_err = my_guitar_fx_display_deinit();
        if(inner_err != ESP_OK){
            ESP_LOGE(TAG, "cleanup failed: %s", esp_err_to_name(inner_err));
        }
        return err;
    }
    return ESP_OK;
}

esp_err_t my_guitar_fx_display_deinit(void){
    esp_err_t err;

    if(manager_cleanup_required){
        _lock_acquire(&lvgl_api_lock);
        err = display_manager_deinit();
        _lock_release(&lvgl_api_lock);

        if(err != ESP_OK){
            ESP_LOGE(TAG, "display_manager_deinit failed");
            return err;
        }
        manager_cleanup_required = false;
    }

    if(display != NULL){
        err = my_ili9341_lvgl_deinit(&display);
        if(err != ESP_OK){
            ESP_LOGE(TAG, "my_ili9341_lvgl_deinit failed");
            return err;
        }
    }
    return ESP_OK;
}