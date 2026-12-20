#pragma once

#include "lvgl.h"

void board_show_dashboard(void (*create)(lv_display_t *));
void board_monitor_battery(void (*update)(int percent, bool charging));
