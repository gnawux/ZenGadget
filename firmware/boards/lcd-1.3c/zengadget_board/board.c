#include "board.h"
#include "imu.h"
#include "prism_board.h"
#include "prism_tap.h"

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

enum {
    PANEL_SIZE = 240, DRAW_BUFFER_ROWS = 24,
    LCD_MOSI = 41, LCD_CLOCK = 40, LCD_CS = 39, LCD_DC = 38, LCD_RESET = 42, LCD_BACKLIGHT = 20,
    IMU_SDA = 47, IMU_SCL = 48, BOOT_BUTTON = 0, DEBOUNCE_SAMPLES = 24 / PRISM_SAMPLE_MS,
    SETUP_HOLD_MS = 1200,
};
static const char *const tag = "zengadget_prism";
static void (*on_tap)(void);
static void (*on_button)(bool held);

static void enable_backlight(void)
{
    const ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE, .timer_num = LEDC_TIMER_0,
        .duty_resolution = LEDC_TIMER_8_BIT, .freq_hz = 5000, .clk_cfg = LEDC_AUTO_CLK,
    };
    const ledc_channel_config_t channel = {
        .gpio_num = LCD_BACKLIGHT, .speed_mode = LEDC_LOW_SPEED_MODE, .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0, .duty = 208,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer));
    ESP_ERROR_CHECK(ledc_channel_config(&channel));
}

void board_show_dashboard(void (*create)(lv_display_t *))
{
    const spi_bus_config_t bus = {
        .sclk_io_num = LCD_CLOCK, .mosi_io_num = LCD_MOSI, .miso_io_num = -1,
        .quadwp_io_num = -1, .quadhd_io_num = -1,
        .max_transfer_sz = PANEL_SIZE * DRAW_BUFFER_ROWS * sizeof(uint16_t),
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));
    const esp_lcd_panel_io_spi_config_t spi = {
        .dc_gpio_num = LCD_DC, .cs_gpio_num = LCD_CS, .pclk_hz = 20 * 1000 * 1000,
        .lcd_cmd_bits = 8, .lcd_param_bits = 8, .trans_queue_depth = 4,
    };
    esp_lcd_panel_io_handle_t io;
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &spi, &io));
    const esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = LCD_RESET, .bits_per_pixel = 16, .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
    };
    esp_lcd_panel_handle_t panel;
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io, &panel_config, &panel));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel, true));
    // The vendor's prism clock uses MADCTL MY and the last 240 rows of GRAM.
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel, false, true));
    ESP_ERROR_CHECK(esp_lcd_panel_set_gap(panel, 0, 80));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));

    const lvgl_port_cfg_t port_config = ESP_LVGL_PORT_INIT_CONFIG();
    ESP_ERROR_CHECK(lvgl_port_init(&port_config));
    const lvgl_port_display_cfg_t display_config = {
        .io_handle = io, .panel_handle = panel,
        .buffer_size = PANEL_SIZE * DRAW_BUFFER_ROWS, .double_buffer = true,
        .hres = PANEL_SIZE, .vres = PANEL_SIZE,
        .color_format = LV_COLOR_FORMAT_RGB565,
        .rotation = {.mirror_y = true},
        .flags = {.buff_dma = true, .swap_bytes = true},
    };
    lv_display_t *display = lvgl_port_add_disp(&display_config);
    ESP_ERROR_CHECK(display ? ESP_OK : ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(lvgl_port_lock(1000) ? ESP_OK : ESP_ERR_TIMEOUT);
    create(display);
    lvgl_port_unlock();
    enable_backlight();
    ESP_LOGI(tag, "240 x 240 aquarium ready");
}

static bool start_imu(qmi8658_dev_t *imu)
{
    const i2c_master_bus_config_t config = {
        .i2c_port = 0, .sda_io_num = IMU_SDA, .scl_io_num = IMU_SCL, .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7, .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus = NULL;
    esp_err_t result = i2c_new_master_bus(&config, &bus);
    if (result == ESP_OK) result = board_init_accelerometer(imu, bus);
    if (result != ESP_OK) {
        ESP_LOGW(tag, "Tap sensor unavailable: %s", esp_err_to_name(result));
        if (imu->dev_handle) i2c_master_bus_rm_device(imu->dev_handle);
        if (bus) i2c_del_master_bus(bus);
        return false;
    }
    ESP_LOGI(tag, "Tap sensor ready");
    return true;
}

static void sample_controls(void *context)
{
    (void)context;
    qmi8658_dev_t imu = {0};
    bool has_imu = start_imu(&imu);
    prism_tap_t detector = {0};
    unsigned button_samples = 0;
    bool stable_button = gpio_get_level(BOOT_BUTTON) == 0;
    bool tap_pending = false;
    bool button_pending = false;
    TickType_t next_sample = xTaskGetTickCount();
    TickType_t pressed_at = next_sample;
    bool button_held = false;
    for (;;) {
        if (has_imu) {
            float x, y, z, peak;
            if (qmi8658_read_accel(&imu, &x, &y, &z) != ESP_OK) {
                detector = (prism_tap_t){0};
            } else if (prism_tap_sample(&detector, x, y, z, &peak)) {
                tap_pending = true;
                ESP_LOGI(tag, "Prism tap: %d mg", (int)peak);
            }
        }
        bool pressed = gpio_get_level(BOOT_BUTTON) == 0;
        if (pressed == stable_button) button_samples = 0;
        else if (++button_samples >= DEBOUNCE_SAMPLES) {
            stable_button = pressed;
            button_samples = 0;
            TickType_t now = xTaskGetTickCount();
            if (pressed) {
                pressed_at = now;
            } else {
                button_held = now - pressed_at >= pdMS_TO_TICKS(SETUP_HOLD_MS);
                button_pending = true;
            }
        }
        if ((tap_pending || button_pending) && lvgl_port_lock(1)) {
            if (button_pending) on_button(button_held);
            if (tap_pending) on_tap();
            tap_pending = button_pending = false;
            lvgl_port_unlock();
        }
        vTaskDelayUntil(&next_sample, pdMS_TO_TICKS(PRISM_SAMPLE_MS));
    }
}

void board_start_prism_controls(void (*tap)(void), void (*button_action)(bool held))
{
    const gpio_config_t button = {
        .pin_bit_mask = 1ULL << BOOT_BUTTON, .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&button));
    on_tap = tap;
    on_button = button_action;
    ESP_ERROR_CHECK(xTaskCreate(sample_controls, "prism_controls", 4096, NULL, 2, NULL) == pdPASS
                    ? ESP_OK : ESP_ERR_NO_MEM);
}

void board_monitor_battery(void (*update)(int percent, bool charging))
{
    (void)update;
}
