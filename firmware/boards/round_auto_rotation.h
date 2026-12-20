#pragma once

#include "driver/i2c_master.h"
#include "lvgl.h"

void board_start_round_auto_rotation(lv_indev_t *touch, i2c_master_bus_handle_t bus);
