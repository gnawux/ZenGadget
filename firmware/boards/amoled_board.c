#include "board.h"

#include "bsp/esp-bsp.h"
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#ifdef ZENGADGET_ROUND_AUTO_ROTATION
#include "round_auto_rotation.h"
#include "round_display.h"
#endif

#if defined(ZENGADGET_AMOLED_1_8_V2) || defined(ZENGADGET_AMOLED_2_16)
#define ZENGADGET_AMOLED_QSPI_PORT
#include "amoled_qspi.h"
#include "esp_lvgl_port.h"
#endif

enum {
    AXP2101_ADDRESS = 0x34,
    AXP2101_STATUS = 0x00,
    AXP2101_BATTERY_PERCENT = 0xa4,
    AXP2101_BATTERY_PRESENT = 1 << 3,
    AXP2101_CURRENT_DIRECTION_SHIFT = 5,
    AXP2101_CHARGING = 1,
    BATTERY_POLL_MS = 3000,
    BATTERY_I2C_TIMEOUT_MS = 20,
};

static bool lock_display(uint32_t timeout_ms)
{
#ifdef ZENGADGET_AMOLED_QSPI_PORT
    return lvgl_port_lock(timeout_ms);
#else
    return bsp_display_lock(timeout_ms) == ESP_OK;
#endif
}

static void unlock_display(void)
{
#ifdef ZENGADGET_AMOLED_QSPI_PORT
    lvgl_port_unlock();
#else
    bsp_display_unlock();
#endif
}

void board_show_dashboard(void (*create)(lv_display_t *))
{
#ifdef ZENGADGET_AMOLED_QSPI_PORT
    lv_indev_t *touch = NULL;
    lv_display_t *display = board_start_qspi_display(&touch);
#elif defined(ZENGADGET_ROUND_AUTO_ROTATION)
    lv_indev_t *touch = NULL;
    lv_display_t *display = board_start_round_amoled(&touch);
#else
    lv_display_t *display = bsp_display_start();
#endif
    ESP_ERROR_CHECK(display ? ESP_OK : ESP_FAIL);
    ESP_ERROR_CHECK(lock_display(UINT32_MAX) ? ESP_OK : ESP_FAIL);
    create(display);
    unlock_display();
    ESP_ERROR_CHECK(bsp_display_brightness_set(35));
#ifdef ZENGADGET_AMOLED_QSPI_PORT
    board_start_auto_rotation(touch);
#elif defined(ZENGADGET_ROUND_AUTO_ROTATION)
    board_start_round_auto_rotation(touch, bsp_i2c_get_handle());
#endif
}

static bool read_battery(i2c_master_dev_handle_t device, int *percent, bool *charging)
{
    const uint8_t status_reg = AXP2101_STATUS;
    uint8_t status[2];
    if (i2c_master_transmit_receive(device, &status_reg, 1, status, sizeof(status), BATTERY_I2C_TIMEOUT_MS) != ESP_OK) {
        return false;
    }
    *percent = -1;
    *charging = false;
    if (!(status[0] & AXP2101_BATTERY_PRESENT)) return true;

    const uint8_t percent_reg = AXP2101_BATTERY_PERCENT;
    uint8_t level;
    if (i2c_master_transmit_receive(device, &percent_reg, 1, &level, 1, BATTERY_I2C_TIMEOUT_MS) != ESP_OK) {
        return false;
    }
    if (level <= 100) {
        *percent = level;
        *charging = (status[1] >> AXP2101_CURRENT_DIRECTION_SHIFT) == AXP2101_CHARGING;
    }
    return true;
}

void board_monitor_battery(void (*update)(int percent, bool charging))
{
    const i2c_device_config_t config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = AXP2101_ADDRESS,
        .scl_speed_hz = 100000,
    };
    i2c_master_bus_handle_t bus = bsp_i2c_get_handle();
    i2c_master_dev_handle_t device;
    if (!bus || i2c_master_bus_add_device(bus, &config, &device) != ESP_OK) return;

    int displayed_percent = -1;
    bool displayed_charging = false;
    unsigned failures = 0;
    for (;;) {
        int percent = -1;
        bool charging = false;
        if (read_battery(device, &percent, &charging)) failures = 0;
        else if (failures < 3) ++failures;
        if ((failures == 0 || failures == 3) &&
            (percent != displayed_percent || charging != displayed_charging) &&
            lock_display(100)) {
            update(percent, charging);
            unlock_display();
            displayed_percent = percent;
            displayed_charging = charging;
        }
        vTaskDelay(pdMS_TO_TICKS(BATTERY_POLL_MS));
    }
}
