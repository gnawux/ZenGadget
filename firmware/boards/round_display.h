#pragma once

#include "lvgl.h"

lv_display_t *board_start_round_display(lv_indev_t **touch);
void board_set_round_display_angle(int32_t angle_tenths);
