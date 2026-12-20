#include "amoled_qspi.h"
#include "orientation.h"

#include "bsp/esp-bsp.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "qmi8658.h"

enum {
    SAMPLE_PERIOD_MS = 125,
    I2C_PROBE_TIMEOUT_MS = 20,
    IMU_RESET_REG = 0x60,
    IMU_RESET_CMD = 0xb0,
    IMU_RESET_DELAY_MS = 20,
    IMU_CTRL1_I2C = 0x60,
};
static const char *const tag = "zengadget_rotation";

#ifdef ZENGADGET_AMOLED_2_16
static const orientation_mount_t mount = ORIENTATION_2_16;
#else
static const orientation_mount_t mount = ORIENTATION_1_8_V2;
#endif

static esp_err_t init_accelerometer(qmi8658_dev_t *imu)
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

static void rotation_task(void *context)
{
    lv_indev_t *touch = context;
    lv_display_t *display = lv_indev_get_display(touch);
    orientation_t orientation = {.candidate = -1};
    qmi8658_dev_t imu = {0};
    esp_err_t result = init_accelerometer(&imu);
    if (result != ESP_OK) {
        ESP_LOGW(tag, "Auto rotation unavailable: %s", esp_err_to_name(result));
        if (imu.dev_handle) i2c_master_bus_rm_device(imu.dev_handle);
        vTaskDelete(NULL);
        return;
    }

    unsigned displayed_turns = 0;
    const lv_display_rotation_t rotations[] = {
        LV_DISPLAY_ROTATION_0, LV_DISPLAY_ROTATION_90, LV_DISPLAY_ROTATION_180, LV_DISPLAY_ROTATION_270,
    };
#ifdef ZENGADGET_ROTATION_DIAGNOSTICS
    unsigned sample = 0;
#endif
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(SAMPLE_PERIOD_MS));
        float x_mg, y_mg, z_mg;
        result = qmi8658_read_accel(&imu, &x_mg, &y_mg, &z_mg);
#ifdef ZENGADGET_ROTATION_DIAGNOSTICS
        bool log_sample = ++sample % 8 == 0;
#endif
        if (result != ESP_OK) {
            orientation_reset_candidate(&orientation);
#ifdef ZENGADGET_ROTATION_DIAGNOSTICS
            if (log_sample) ESP_LOGW(tag, "IMU sample failed: %s", esp_err_to_name(result));
#endif
            continue;
        }
        unsigned turns = orientation_sample(&orientation, mount, x_mg / 1000.0f, y_mg / 1000.0f, z_mg / 1000.0f);
#ifdef ZENGADGET_ROTATION_DIAGNOSTICS
        if (log_sample) {
            ESP_LOGI(tag, "IMU x=%d y=%d z=%d mg candidate=%d consecutive=%u target=%u displayed=%u",
                     (int)x_mg, (int)y_mg, (int)z_mg, orientation.candidate,
                     orientation.samples, turns * 90, displayed_turns * 90);
        }
#endif
        if (turns != displayed_turns && orientation.samples == ORIENTATION_STABLE_SAMPLES && lvgl_port_lock(100)) {
            if (lv_indev_get_state(touch) != LV_INDEV_STATE_PRESSED) {
                lv_display_set_rotation(display, rotations[turns]);
                displayed_turns = turns;
                ESP_LOGI(tag, "Dashboard rotated to %u degrees", turns * 90);
            }
            lvgl_port_unlock();
        }
    }
}

void board_start_auto_rotation(lv_indev_t *touch)
{
    if (xTaskCreate(rotation_task, "zg_rotation", 3072, touch, 1, NULL) != pdPASS) {
        ESP_LOGW(tag, "Could not start auto rotation");
    }
}
