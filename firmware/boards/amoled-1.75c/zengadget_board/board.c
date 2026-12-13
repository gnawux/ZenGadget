#include "board.h"

#include "bsp/esp32_s3_touch_amoled_1_75c.h"

void board_show_dashboard(void (*create)(lv_display_t *))
{
    lv_display_t *display = bsp_display_start();
    ESP_ERROR_CHECK(display ? ESP_OK : ESP_FAIL);
    ESP_ERROR_CHECK(bsp_display_lock(UINT32_MAX));
    create(display);
    bsp_display_unlock();
    ESP_ERROR_CHECK(bsp_display_brightness_set(35));
}
