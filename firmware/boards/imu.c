#include "imu.h"

#include "bsp/esp-bsp.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

enum {
    I2C_PROBE_TIMEOUT_MS = 20,
    IMU_RESET_REG = 0x60,
    IMU_RESET_CMD = 0xb0,
    IMU_RESET_DELAY_MS = 20,
    IMU_CTRL1_I2C = 0x60,
};

esp_err_t board_init_accelerometer(qmi8658_dev_t *imu)
{
    i2c_master_bus_handle_t bus = bsp_i2c_get_handle();
    if (!bus) return ESP_ERR_INVALID_STATE;
    uint8_t address = QMI8658_ADDRESS_HIGH;
    if (i2c_master_probe(bus, address, I2C_PROBE_TIMEOUT_MS) != ESP_OK) address = QMI8658_ADDRESS_LOW;
    esp_err_t result = qmi8658_init(imu, bus, address);
    if (result == ESP_OK) result = qmi8658_write_register(imu, IMU_RESET_REG, IMU_RESET_CMD);
    if (result == ESP_OK) {
        vTaskDelay(pdMS_TO_TICKS(IMU_RESET_DELAY_MS));
        result = qmi8658_write_register(imu, QMI8658_CTRL1, IMU_CTRL1_I2C);
    }
    if (result == ESP_OK) result = qmi8658_set_accel_range(imu, QMI8658_ACCEL_RANGE_4G);
    if (result == ESP_OK) result = qmi8658_set_accel_odr(imu, QMI8658_ACCEL_ODR_250HZ);
    if (result == ESP_OK) result = qmi8658_enable_sensors(imu, QMI8658_ENABLE_ACCEL);
    qmi8658_set_accel_unit_mg(imu, true);
    return result;
}
