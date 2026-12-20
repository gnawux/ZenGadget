#pragma once

#include "lvgl.h"

lv_display_t *board_start_qspi_display(lv_indev_t **touch);
void board_start_auto_rotation(lv_indev_t *touch);
