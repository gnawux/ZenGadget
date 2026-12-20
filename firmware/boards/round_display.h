#pragma once

#include "lvgl.h"

lv_display_t *board_start_round_amoled(lv_indev_t **touch);
void round_display_bind(lv_display_t *disp, lv_indev_t *touch, void (*present_frame)(const lv_area_t *));
void round_display_sample(uint16_t *dest, int32_t stride, const lv_area_t *area);
void board_set_round_display_angle(int32_t angle_tenths);
