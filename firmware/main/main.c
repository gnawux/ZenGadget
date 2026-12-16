#include "esp_log.h"
#include "board.h"
#include "dashboard.h"

#ifdef ZENGADGET_USB_LIVE
#include "usb_live.h"
#endif

void app_main(void)
{
#ifdef ZENGADGET_USB_LIVE
    ESP_LOGI("zengadget", "Starting USB live test (%s)", ZENGADGET_BOARD);
    board_show_dashboard(usb_live_dashboard_create);
    usb_live_start();
#else
    ESP_LOGI("zengadget", "Starting offline dashboard (%s)", ZENGADGET_BOARD);
    board_show_dashboard(dashboard_create);
#endif
}
