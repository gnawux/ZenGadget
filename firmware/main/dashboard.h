#pragma once

#include "lvgl.h"
#include "dashboard_data.h"

typedef enum {
    DASHBOARD_LIVE_IDLE,
    DASHBOARD_LIVE_REFRESHING,
    DASHBOARD_LIVE_READY,
    DASHBOARD_LIVE_PARTIAL,
    DASHBOARD_LIVE_STALE,
    DASHBOARD_LIVE_ERROR,
    DASHBOARD_LIVE_USB_SETUP,
    DASHBOARD_LIVE_SETUP_FAILED,
} dashboard_live_status_t;

void dashboard_create(lv_display_t *display);
void dashboard_use_square_amoled(void);
void dashboard_use_prism(void);
void dashboard_prism_button(bool held);
void dashboard_create_live(lv_display_t *display, void (*request_refresh)(void));
void dashboard_set_setup_action(void (*request_setup)(void));
void dashboard_set_live_status(dashboard_live_status_t status, const dashboard_snapshot_t *data);
void dashboard_set_battery(int percent, bool charging);
