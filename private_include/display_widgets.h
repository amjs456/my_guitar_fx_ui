#ifndef DISPLAY_WIDGETS_H
#define DISPLAY_WIDGETS_H

#include "misc/lv_types.h"
#include "esp_err.h"

lv_obj_t *create_header();
esp_err_t delete_header(void);
lv_obj_t *create_back_btn(lv_obj_t *parent);

#endif