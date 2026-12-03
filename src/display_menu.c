#include "display_menu.h"

#include "lvgl.h"

#include "display_manager.h"
#include "display_callbacks.h"

lv_obj_t *create_menu_screen(lv_obj_t *menu_buttons[], size_t count){
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_pad_all(screen, 0, 0);
    lv_obj_set_style_pad_top(screen, HEADER_HEIGHT + 10, 0);

    lv_obj_set_name(screen, APP_NAME);

    for(int i = 0; i < count; i++){
        lv_obj_t *btn = lv_obj_create(screen);
        lv_obj_t *btn_lbl = lv_label_create(btn);
        lv_label_set_text(btn_lbl, lv_obj_get_name(menu_buttons[i]));
        lv_obj_set_user_data(btn, menu_buttons[i]);
        lv_obj_add_event_cb(btn, menu_button_cb, LV_EVENT_CLICKED, NULL);
    }
    

    return screen;
}