#include "round_auto_rotation.h"
#include "imu.h"
#include "round_display.h"
#include "round_orientation.h"

#include "esp_lv_adapter.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#ifdef ZENGADGET_ROTATION_DIAGNOSTICS
#include "esp_timer.h"
#endif

enum { SAMPLE_PERIOD_MS = 125 };
static const char *const tag = "zengadget_round";
static i2c_master_bus_handle_t imu_bus;

#ifdef ZENGADGET_ROTATION_DIAGNOSTICS
static int32_t angle_displayed;

static void log_refresh_cost(lv_event_t *event)
{
    static int64_t started, window_start, total, maximum;
    static unsigned refreshes;
    static bool flushed;
    int64_t now = esp_timer_get_time();
    if (lv_event_get_code(event) == LV_EVENT_REFR_START) {
        started = now;
        flushed = false;
        if (!window_start) window_start = now;
        return;
    }
    if (lv_event_get_code(event) == LV_EVENT_FLUSH_FINISH) {
        flushed = true;
        return;
    }
    if (!started || !flushed) return;
    int64_t elapsed = now - started;
    started = 0;
    total += elapsed;
    if (elapsed > maximum) maximum = elapsed;
    ++refreshes;
    if (now - window_start >= 3000000) {
        ESP_LOGI(tag, "Angle=%d/10 deg, %u refreshes in %ld ms, mean=%ld ms, max=%ld ms",
                 (int)angle_displayed, refreshes, (long)((now - window_start) / 1000),
                 (long)(total / refreshes / 1000), (long)(maximum / 1000));
        window_start = now;
        total = 0;
        maximum = 0;
        refreshes = 0;
    }
}
#endif

static void round_rotation_task(void *context)
{
    lv_indev_t *touch = context;
    qmi8658_dev_t imu = {0};
    esp_err_t result = board_init_accelerometer(&imu, imu_bus);
    if (result != ESP_OK) {
        ESP_LOGW(tag, "Clock-position rotation unavailable: %s", esp_err_to_name(result));
        if (imu.dev_handle) i2c_master_bus_rm_device(imu.dev_handle);
        vTaskDelete(NULL);
        return;
    }

#ifdef ZENGADGET_ROTATION_DIAGNOSTICS
    if (esp_lv_adapter_lock(UINT32_MAX) == ESP_OK) {
        lv_display_t *display = lv_indev_get_display(touch);
        lv_display_add_event_cb(display, log_refresh_cost, LV_EVENT_REFR_START, NULL);
        lv_display_add_event_cb(display, log_refresh_cost, LV_EVENT_FLUSH_FINISH, NULL);
        lv_display_add_event_cb(display, log_refresh_cost, LV_EVENT_REFR_READY, NULL);
        esp_lv_adapter_unlock();
    }
#endif

    round_orientation_t state = {0};
    int32_t displayed = 0;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(SAMPLE_PERIOD_MS));
        float x_mg, y_mg, z_mg;
        if (qmi8658_read_accel(&imu, &x_mg, &y_mg, &z_mg) != ESP_OK) {
            state.samples = 0;
            continue;
        }
        int32_t target;
        if (!round_orientation_sample(&state, x_mg / 1000.0f, y_mg / 1000.0f, z_mg / 1000.0f,
                                      displayed, &target) || esp_lv_adapter_lock(50) != ESP_OK) continue;
        if (lv_indev_get_state(touch) != LV_INDEV_STATE_PRESSED) {
            board_set_round_display_angle(target);
            displayed = target;
#ifdef ZENGADGET_ROTATION_DIAGNOSTICS
            angle_displayed = target;
            ESP_LOGI(tag, "Accelerometer (mg): x=%d y=%d z=%d", (int)x_mg, (int)y_mg, (int)z_mg);
#endif
            ESP_LOGI(tag, "Dashboard angle: %d tenths of a degree", (int)displayed);
        }
        esp_lv_adapter_unlock();
    }
}

void board_start_round_auto_rotation(lv_indev_t *touch, i2c_master_bus_handle_t bus)
{
    imu_bus = bus;
    if (!touch || xTaskCreate(round_rotation_task, "zg_round_rotate", 3072, touch, 1, NULL) != pdPASS) {
        ESP_LOGW(tag, "Could not start clock-position rotation");
    }
}
