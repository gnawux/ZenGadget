#include "esp_log.h"
#include "esp_system.h"
#include "board.h"
#include "dashboard.h"

#ifdef ZENGADGET_PRISM
#include "prism_board.h"
#include "quota_aquarium.h"
#endif

#ifdef ZENGADGET_USB_LIVE
#include "usb_live.h"
#endif

void app_main(void)
{
    static const char *const reset_names[] = {
        [ESP_RST_UNKNOWN] = "unknown",
        [ESP_RST_POWERON] = "power-on",
        [ESP_RST_EXT] = "external",
        [ESP_RST_SW] = "software",
        [ESP_RST_PANIC] = "panic",
        [ESP_RST_INT_WDT] = "interrupt-watchdog",
        [ESP_RST_TASK_WDT] = "task-watchdog",
        [ESP_RST_WDT] = "watchdog",
        [ESP_RST_DEEPSLEEP] = "deep-sleep",
        [ESP_RST_BROWNOUT] = "brownout",
        [ESP_RST_SDIO] = "sdio",
        [ESP_RST_USB] = "usb",
        [ESP_RST_JTAG] = "jtag",
        [ESP_RST_EFUSE] = "efuse",
        [ESP_RST_PWR_GLITCH] = "power-glitch",
        [ESP_RST_CPU_LOCKUP] = "cpu-lockup",
    };
    unsigned reason = esp_reset_reason();
    const char *name = reason < sizeof(reset_names) / sizeof(reset_names[0]) ? reset_names[reason] : NULL;
    ESP_LOGI("zengadget", "Reset reason: %s (%u)", name ? name : "unknown", reason);
#ifdef ZENGADGET_AMOLED_SQUARE
    dashboard_use_square_amoled();
#endif
#ifdef ZENGADGET_PRISM
    dashboard_use_prism();
#endif
#ifdef ZENGADGET_USB_LIVE
    ESP_LOGI("zengadget", "Starting USB live test (%s)", ZENGADGET_BOARD);
    board_show_dashboard(usb_live_dashboard_create);
    usb_live_start();
#else
    ESP_LOGI("zengadget", "Starting offline dashboard (%s)", ZENGADGET_BOARD);
    board_show_dashboard(dashboard_create);
#endif
#ifdef ZENGADGET_PRISM
    board_start_prism_controls(quota_aquarium_trigger_tap, dashboard_prism_button);
#endif
    board_monitor_battery(dashboard_set_battery);
}
