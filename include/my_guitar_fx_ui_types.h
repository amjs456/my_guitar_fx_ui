#ifndef MY_GUITAR_FX_UI_TYPES_H
#define MY_GUITAR_FX_UI_TYPES_H

#include "lvgl.h"

typedef struct {
    const char *title;
    const char *unit;
    int min;
    int max;
    int *value; 
} slider_config_t;

#endif