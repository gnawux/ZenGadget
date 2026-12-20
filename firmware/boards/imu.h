#pragma once

#include "qmi8658.h"

esp_err_t board_init_accelerometer(qmi8658_dev_t *imu, i2c_master_bus_handle_t bus);
