#include "board.h"

#include "driver/i2c_master.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_lcd_touch_gt911.h"
#include "esp_lv_adapter.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "st7701_init.h"

#ifdef ZENGADGET_ROUND_AUTO_ROTATION
#include <stdatomic.h>
#include <string.h>

#include "esp_log.h"
#include "freertos/semphr.h"
#include "round_auto_rotation.h"
#include "round_display.h"
#endif

enum {
    PANEL_SIZE = 480, BACKLIGHT_GPIO = 6, TOUCH_INTERRUPT_GPIO = 16,
    EXPANDER_OUTPUT = 0x01, EXPANDER_DIRECTION = 0x03,
    PANEL_RESET = 1 << 0, PANEL_CS = 1 << 2,
};

static uint8_t expander_read(i2c_master_dev_handle_t expander, uint8_t reg)
{
    uint8_t value;
    ESP_ERROR_CHECK(i2c_master_transmit_receive(expander, &reg, 1, &value, 1, 100));
    return value;
}

static void expander_write(i2c_master_dev_handle_t expander, uint8_t reg, uint8_t value)
{
    const uint8_t packet[] = {reg, value};
    ESP_ERROR_CHECK(i2c_master_transmit(expander, packet, sizeof(packet), 100));
}

static void send_panel_byte(spi_device_handle_t spi, bool is_data, uint8_t value)
{
    spi_transaction_t transaction = {.cmd = is_data, .addr = value};
    ESP_ERROR_CHECK(spi_device_polling_transmit(spi, &transaction));
}

static void init_panel_controller(i2c_master_bus_handle_t bus)
{
    i2c_master_dev_handle_t expander;
    const i2c_device_config_t expander_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = 0x20, .scl_speed_hz = 400000,
    };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &expander_config, &expander));
    uint8_t output = expander_read(expander, EXPANDER_OUTPUT) | PANEL_CS | PANEL_RESET;
    expander_write(expander, EXPANDER_OUTPUT, output);
    expander_write(expander, EXPANDER_DIRECTION,
                   expander_read(expander, EXPANDER_DIRECTION) & ~(PANEL_CS | PANEL_RESET));
    expander_write(expander, EXPANDER_OUTPUT, output & ~PANEL_RESET);
    vTaskDelay(pdMS_TO_TICKS(10));
    expander_write(expander, EXPANDER_OUTPUT, output);
    vTaskDelay(pdMS_TO_TICKS(110));

    const spi_bus_config_t spi_bus_config = {
        .mosi_io_num = 1, .sclk_io_num = 2, .miso_io_num = -1,
        .quadwp_io_num = -1, .quadhd_io_num = -1,
    };
    const spi_device_interface_config_t spi_config = {
        .clock_speed_hz = 4000000, .mode = 0, .spics_io_num = -1,
        .command_bits = 1, .address_bits = 8, .queue_size = 1,
    };
    spi_device_handle_t spi;
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &spi_bus_config, SPI_DMA_DISABLED));
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &spi_config, &spi));
    expander_write(expander, EXPANDER_OUTPUT, output & ~PANEL_CS);
    vTaskDelay(pdMS_TO_TICKS(10));
    for (size_t entry = 0; entry < sizeof(panel_init) / sizeof(panel_init[0]); ++entry) {
        send_panel_byte(spi, false, panel_init[entry].command);
        for (size_t index = 0; index < panel_init[entry].count; ++index) {
            send_panel_byte(spi, true, panel_init[entry].bytes[index]);
        }
        if (panel_init[entry].delay_ms) {
            vTaskDelay(pdMS_TO_TICKS(panel_init[entry].delay_ms));
        }
    }
    expander_write(expander, EXPANDER_OUTPUT, output);
    ESP_ERROR_CHECK(spi_bus_remove_device(spi));
    ESP_ERROR_CHECK(spi_bus_free(SPI2_HOST));
    ESP_ERROR_CHECK(i2c_master_bus_rm_device(expander));
}

static esp_lcd_panel_handle_t init_rgb_panel(void)
{
    esp_lcd_panel_handle_t panel;
    const esp_lcd_rgb_panel_config_t config = {
        .clk_src = LCD_CLK_SRC_DEFAULT, .data_width = 16,
#ifdef ZENGADGET_ROUND_AUTO_ROTATION
        .num_fbs = 2,
#else
        .num_fbs = esp_lv_adapter_get_required_frame_buffer_count(ESP_LV_ADAPTER_TEAR_AVOID_MODE_DEFAULT_RGB,
                                                                  ESP_LV_ADAPTER_ROTATE_0),
#endif
        .bounce_buffer_size_px = PANEL_SIZE * 10,
        .disp_gpio_num = -1, .pclk_gpio_num = 41, .vsync_gpio_num = 39,
        .hsync_gpio_num = 38, .de_gpio_num = 40,
        .data_gpio_nums = {5, 45, 48, 47, 21, 14, 13, 12, 11, 10, 9, 46, 3, 8, 18, 17},
        .timings = {
            .pclk_hz = 12000000, .h_res = PANEL_SIZE, .v_res = PANEL_SIZE,
            .hsync_back_porch = 10, .hsync_front_porch = 50, .hsync_pulse_width = 8,
            .vsync_back_porch = 18, .vsync_front_porch = 8, .vsync_pulse_width = 2,
        },
        .flags.fb_in_psram = true,
    };
    ESP_ERROR_CHECK(esp_lcd_new_rgb_panel(&config, &panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
    return panel;
}

#ifdef ZENGADGET_ROUND_AUTO_ROTATION
static esp_lcd_panel_handle_t rgb_panel;
static void *framebuffers[2];
static SemaphoreHandle_t frame_switched;
static atomic_bool awaiting_switch;
static bool submitted_frame;
static unsigned front_buffer;
static lv_area_t previous_update = {0, 0, PANEL_SIZE - 1, PANEL_SIZE - 1};
static bool redraw_full_frame = true;

static bool IRAM_ATTR frame_buffer_complete(esp_lcd_panel_handle_t panel,
                                           const esp_lcd_rgb_panel_event_data_t *event, void *context)
{
    if (!atomic_load(&awaiting_switch)) return false;
    atomic_store(&awaiting_switch, false);
    BaseType_t wake = pdFALSE;
    xSemaphoreGiveFromISR(frame_switched, &wake);
    return wake == pdTRUE;
}

static void present_rotated_frame(const lv_area_t *area)
{
    static const lv_area_t full = {0, 0, PANEL_SIZE - 1, PANEL_SIZE - 1};
    if (submitted_frame && xSemaphoreTake(frame_switched, pdMS_TO_TICKS(100)) != pdTRUE) {
        if (!redraw_full_frame) ESP_LOGW("zengadget_rgb", "Frame switch timed out");
        redraw_full_frame = true;
        return;
    }
    unsigned back_buffer = front_buffer ^ 1;
    const lv_area_t *update = redraw_full_frame ? &full : area;
    uint16_t *back = framebuffers[back_buffer];
    const uint16_t *front = framebuffers[front_buffer];

    // The hidden buffer is one frame behind. Copy the previous delta unless the new one covers it.
    if (previous_update.x1 < update->x1 || previous_update.x2 > update->x2 ||
        previous_update.y1 < update->y1 || previous_update.y2 > update->y2) {
        size_t bytes = lv_area_get_width(&previous_update) * sizeof(*back);
        for (int y = previous_update.y1; y <= previous_update.y2; ++y) {
            int offset = y * PANEL_SIZE + previous_update.x1;
            memcpy(back + offset, front + offset, bytes);
        }
    }
    round_display_sample(back + update->y1 * PANEL_SIZE + update->x1, PANEL_SIZE, update);
    esp_err_t result = esp_lcd_panel_draw_bitmap(rgb_panel, 0, 0, PANEL_SIZE, PANEL_SIZE, back);
    submitted_frame = result == ESP_OK;
    redraw_full_frame = !submitted_frame;
    if (submitted_frame) {
        // With bounce buffers the driver latches this submission at a frame boundary.
        atomic_store(&awaiting_switch, true);
        front_buffer = back_buffer;
        previous_update = *update;
    } else {
        ESP_LOGE("zengadget_rgb", "Frame submission failed: %s", esp_err_to_name(result));
    }
}

static void bind_rotated_rgb(esp_lcd_panel_handle_t panel, lv_display_t *display, lv_indev_t *indev)
{
    rgb_panel = panel;
    ESP_ERROR_CHECK(esp_lcd_rgb_panel_get_frame_buffer(panel, 2, &framebuffers[0], &framebuffers[1]));
    frame_switched = xSemaphoreCreateBinary();
    ESP_ERROR_CHECK(frame_switched ? ESP_OK : ESP_ERR_NO_MEM);
    const esp_lcd_rgb_panel_event_callbacks_t events = {.on_frame_buf_complete = frame_buffer_complete};
    ESP_ERROR_CHECK(esp_lcd_rgb_panel_register_event_callbacks(panel, &events, NULL));
    round_display_bind(display, indev, present_rotated_frame);
}
#endif

static esp_lcd_touch_handle_t init_touch(i2c_master_bus_handle_t bus)
{
    esp_lcd_panel_io_handle_t touch_io;
    esp_lcd_panel_io_i2c_config_t io_config = ESP_LCD_TOUCH_IO_I2C_GT911_CONFIG();
    io_config.scl_speed_hz = 400000;
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c(bus, &io_config, &touch_io));
    const esp_lcd_touch_config_t touch_config = {
        .x_max = PANEL_SIZE, .y_max = PANEL_SIZE,
        .rst_gpio_num = -1, .int_gpio_num = TOUCH_INTERRUPT_GPIO,
    };
    esp_lcd_touch_handle_t touch;
    ESP_ERROR_CHECK(esp_lcd_touch_new_i2c_gt911(touch_io, &touch_config, &touch));
    return touch;
}

static void enable_backlight(void)
{
    const ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE, .timer_num = LEDC_TIMER_0,
        .duty_resolution = LEDC_TIMER_10_BIT, .freq_hz = 5000, .clk_cfg = LEDC_AUTO_CLK,
    };
    const ledc_channel_config_t channel = {
        .gpio_num = BACKLIGHT_GPIO, .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0, .timer_sel = LEDC_TIMER_0, .duty = 358,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer));
    ESP_ERROR_CHECK(ledc_channel_config(&channel));
}

void board_show_dashboard(void (*create)(lv_display_t *))
{
    i2c_master_bus_handle_t bus;
    const i2c_master_bus_config_t bus_config = {
        .i2c_port = 0, .sda_io_num = 15, .scl_io_num = 7, .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7, .flags.enable_internal_pullup = true,
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus));
    init_panel_controller(bus);
    esp_lcd_panel_handle_t panel = init_rgb_panel();
    esp_lcd_touch_handle_t touch = init_touch(bus);

    esp_lv_adapter_config_t adapter = ESP_LV_ADAPTER_DEFAULT_CONFIG();
#ifdef ZENGADGET_ROUND_AUTO_ROTATION
    // Serialize frame submissions with the LCD interrupt on the core that initialized the panel.
    adapter.task_core_id = xPortGetCoreID();
#endif
    ESP_ERROR_CHECK(esp_lv_adapter_init(&adapter));
#ifdef ZENGADGET_ROUND_AUTO_ROTATION
    ESP_ERROR_CHECK(esp_lv_adapter_set_default_display_idf_callback_registration_enabled(false));
    const esp_lv_adapter_display_config_t config = {
        .panel = panel,
        .profile = {
            .interface = ESP_LV_ADAPTER_PANEL_IF_RGB,
            .hor_res = PANEL_SIZE, .ver_res = PANEL_SIZE,
            .buffer_height = 50, .use_psram = true,
        },
        .tear_avoid_mode = ESP_LV_ADAPTER_TEAR_AVOID_MODE_NONE,
    };
#else
    const esp_lv_adapter_display_config_t config = ESP_LV_ADAPTER_DISPLAY_RGB_DEFAULT_CONFIG(
        panel, NULL, PANEL_SIZE, PANEL_SIZE, ESP_LV_ADAPTER_ROTATE_0);
#endif
    lv_display_t *display = esp_lv_adapter_register_display(&config);
    ESP_ERROR_CHECK(display ? ESP_OK : ESP_FAIL);
    const esp_lv_adapter_touch_config_t input = ESP_LV_ADAPTER_TOUCH_DEFAULT_CONFIG(display, touch);
    lv_indev_t *indev = esp_lv_adapter_register_touch(&input);
    ESP_ERROR_CHECK(indev ? ESP_OK : ESP_FAIL);
#ifdef ZENGADGET_ROUND_AUTO_ROTATION
    bind_rotated_rgb(panel, display, indev);
#endif
    create(display);
    ESP_ERROR_CHECK(esp_lv_adapter_start());
    enable_backlight();
#ifdef ZENGADGET_ROUND_AUTO_ROTATION
    board_start_round_auto_rotation(indev, bus);
#endif
}

void board_monitor_battery(void (*update)(int percent, bool charging))
{
    (void)update;
}
