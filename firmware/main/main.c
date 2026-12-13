#include "esp_log.h"
#include "board.h"
#include "dashboard.h"

void app_main(void)
{
    ESP_LOGI("zengadget", "Starting offline dashboard (%s)", ZENGADGET_BOARD);
    board_show_dashboard(dashboard_create);
}
