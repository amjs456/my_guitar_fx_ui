#include "display/lv_display.h"

#include "my_guitar_fx_core.h"
#include <stddef.h>

#define HEADER_HEIGHT 10
#define APP_NAME "MY GUITAR FX"


esp_err_t display_manager_init(fx_t fx_array[], size_t fx_array_length);
esp_err_t display_manager_deinit(void);