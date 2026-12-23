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
static bool manager_initialized = false;

esp_err_t my_guitar_fx_display_init(fx_t fx_array[], size_t fx_array_length){
    if(fx_array == NULL || fx_array_length == 0 || fx_array_length > CONFIG_MAX_FX_COUNT){
        return ESP_ERR_INVALID_ARG;
    }

    if(display != NULL || manager_initialized){
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t inner_err;

    esp_err_t err = my_ili9341_lvgl_init(&display);
    if(err != ESP_OK){
        ESP_LOGE(TAG, "my_ili9341_lvgl_init failed: %s", esp_err_to_name(err));
        return err;
    }

    _lock_acquire(&lvgl_api_lock);
    err = display_manager_init(fx_array, fx_array_length);
    if(err != ESP_OK){
        ESP_LOGE(TAG, "display_manager_init failed");
        goto cleanup;
    }
    manager_initialized = true;
    _lock_release(&lvgl_api_lock);
    return ESP_OK;

cleanup:
    inner_err = display_manager_deinit();
    if(inner_err != ESP_OK){
        ESP_LOGE(TAG, "display_manager_deinit failed: %s", esp_err_to_name(inner_err));
    }
    _lock_release(&lvgl_api_lock);

    inner_err = my_ili9341_lvgl_deinit(&display);
    if(inner_err != ESP_OK){
        ESP_LOGE(TAG, "my_ili9341_lvgl_deinit failed: %s", esp_err_to_name(inner_err));
    }

    return err;
}

esp_err_t my_guitar_fx_display_deinit(void){
    esp_err_t err;

    if(manager_initialized){
        _lock_acquire(&lvgl_api_lock);
        err = display_manager_deinit();
        _lock_release(&lvgl_api_lock);

        if(err != ESP_OK){
            ESP_LOGE(TAG, "display_manager_deinit failed");
            return err;
        }
        manager_initialized = false;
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