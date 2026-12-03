#include "display/lv_display.h"

#include "my_guitar_fx_core.h"
#include <stddef.h>

#define HEADER_HEIGHT 10
#define APP_NAME "MY GUITAR FX"


void display_manager(lv_display_t *disp, fx_t fx_array[], size_t fx_array_length);