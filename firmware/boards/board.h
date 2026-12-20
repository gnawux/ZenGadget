#pragma once

#include "lvgl.h"

void board_show_dashboard(void (*create)(lv_display_t *));
void board_monitor_battery(void (*update)(int percent, bool charging));
void board_start_round_auto_rotation(lv_indev_t *touch);
