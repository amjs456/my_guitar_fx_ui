#ifndef DISPLAY_EFFECTER_H
#define DISPLAY_EFFECTER_H

#include "misc/lv_types.h"

#include "my_guitar_fx_types.h"


lv_obj_t *create_effecter_btn(lv_obj_t *parent, fx_t fx_array[], int idx);
esp_err_t delete_effecter_btn(void);
esp_err_t create_effecter_screen(fx_t fx_array[], size_t fx_array_length);
esp_err_t delete_effecter_screen(void);
lv_obj_t *create_effecter_list(fx_t fx_array[], size_t fx_array_length);
esp_err_t delete_effecter_list(lv_obj_t **screen);

#endif