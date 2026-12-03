#include "display_widgets.h"

#include "lvgl.h"

#include "display_manager.h"
#include "display_callbacks.h"

extern lv_obj_t *title_lbl;


lv_obj_t *create_header(){
    lv_obj_t *container = lv_obj_create(lv_layer_top());
    lv_obj_set_style_pad_all(container, 0, 0);
    lv_obj_set_size(container, lv_pct(100), lv_pct(HEADER_HEIGHT));
    lv_obj_set_style_radius(container, 0, 0);
    lv_obj_align(container, LV_ALIGN_TOP_MID, 0, 0);
    title_lbl = lv_label_create(container);
    lv_label_set_text(title_lbl, APP_NAME);
    return container;
}


lv_obj_t *create_back_btn(lv_obj_t *parent){
    lv_obj_t *back_btn  = lv_button_create(parent);
    lv_obj_t *back_lbl = lv_label_create(back_btn);
    lv_obj_center(back_lbl);
    lv_label_set_text(back_lbl, "Back");
    lv_obj_add_event_cb(back_btn, back_button_event_cb, LV_EVENT_CLICKED, NULL);
    return back_btn;
}