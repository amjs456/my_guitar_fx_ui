#ifndef DISPLAY_CALLBACKS_H
#define DISPLAY_CALLBACKS_H


#include "misc/lv_types.h"

void fx_button_event_cb(lv_event_t *e);
void effecter_switch_cb(lv_event_t *e);
void back_button_event_cb(lv_event_t *e);
void drag_event_cb(lv_event_t *e);
void menu_button_cb(lv_event_t *e);

#endif