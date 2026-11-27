#ifndef SLIDER_H
#define SLIDER_H

#include "my_guitar_fx_ui_types.h"
#include "lvgl.h"

lv_obj_t *create_slider(lv_obj_t *parent, slider_config_t *configs, size_t config_count);

#endif