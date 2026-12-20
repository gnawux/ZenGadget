#include "round_display.h"

#include "bsp/esp-bsp.h"
#include "bsp/touch.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

enum { WIDTH = BSP_LCD_H_RES, HEIGHT = BSP_LCD_V_RES, STRIP_ROWS = 8 };
static esp_lcd_panel_handle_t panel;
static SemaphoreHandle_t transfer_done;
static uint16_t *strip[2];

static bool IRAM_ATTR color_done(esp_lcd_panel_io_handle_t io,
                                  esp_lcd_panel_io_event_data_t *event, void *context)
{
    BaseType_t wake = pdFALSE;
    xSemaphoreGiveFromISR(transfer_done, &wake);
    return wake == pdTRUE;
}

static void present(const lv_area_t *area)
{
    bool in_flight = false;
    unsigned buffer_index = 0;
    for (int y = area->y1; y <= area->y2; y += STRIP_ROWS) {
        int end_y = LV_MIN(y + STRIP_ROWS, area->y2 + 1);
        const lv_area_t rows = {area->x1, y, area->x2, end_y - 1};
        int32_t width = lv_area_get_width(&rows);
        round_display_sample(strip[buffer_index], width, &rows);
        lv_draw_sw_rgb565_swap(strip[buffer_index], width * (end_y - y));
        if (in_flight) xSemaphoreTake(transfer_done, portMAX_DELAY);
        esp_err_t result = esp_lcd_panel_draw_bitmap(panel, area->x1, y, area->x2 + 1, end_y,
                                                     strip[buffer_index]);
        in_flight = result == ESP_OK;
        if (!in_flight) {
            ESP_LOGE("zengadget_round", "LCD transfer failed: %s", esp_err_to_name(result));
            break;
        }
        buffer_index ^= 1;
    }
    if (in_flight) xSemaphoreTake(transfer_done, portMAX_DELAY);
}

lv_display_t *board_start_round_amoled(lv_indev_t **touch)
{
    const size_t strip_bytes = WIDTH * STRIP_ROWS * sizeof(uint16_t);
    strip[0] = heap_caps_malloc(strip_bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    strip[1] = heap_caps_malloc(strip_bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    transfer_done = xSemaphoreCreateBinary();
    ESP_ERROR_CHECK(strip[0] && strip[1] && transfer_done ? ESP_OK : ESP_ERR_NO_MEM);

    const esp_lv_adapter_config_t adapter = ESP_LV_ADAPTER_DEFAULT_CONFIG();
    ESP_ERROR_CHECK(esp_lv_adapter_init(&adapter));
    ESP_ERROR_CHECK(esp_lv_adapter_set_default_display_idf_callback_registration_enabled(false));
    const bsp_display_config_t panel_config = {.max_transfer_sz = strip_bytes};
    esp_lcd_panel_io_handle_t io;
    ESP_ERROR_CHECK(bsp_display_new(&panel_config, &panel, &io));
    const esp_lcd_panel_io_callbacks_t callbacks = {.on_color_trans_done = color_done};
    ESP_ERROR_CHECK(esp_lcd_panel_io_register_event_callbacks(io, &callbacks, NULL));
    const esp_lv_adapter_display_config_t display_config = {
        .panel = panel,
        .panel_io = io,
        .profile = {
            .interface = ESP_LV_ADAPTER_PANEL_IF_OTHER,
            .hor_res = WIDTH,
            .ver_res = HEIGHT,
            .buffer_height = 50,
            .use_psram = true,
        },
        .tear_avoid_mode = ESP_LV_ADAPTER_TEAR_AVOID_MODE_NONE,
    };
    lv_display_t *display = esp_lv_adapter_register_display(&display_config);
    ESP_ERROR_CHECK(display ? ESP_OK : ESP_FAIL);

    const bsp_display_cfg_t touch_board = {.touch_flags = {.mirror_x = true, .mirror_y = true}};
    esp_lcd_touch_handle_t touch_panel;
    ESP_ERROR_CHECK(bsp_touch_new(&touch_board, &touch_panel));
    const esp_lv_adapter_touch_config_t touch_config = ESP_LV_ADAPTER_TOUCH_DEFAULT_CONFIG(display, touch_panel);
    *touch = esp_lv_adapter_register_touch(&touch_config);
    ESP_ERROR_CHECK(*touch ? ESP_OK : ESP_FAIL);
    round_display_bind(display, *touch, present);
    ESP_ERROR_CHECK(bsp_display_brightness_init());
    ESP_ERROR_CHECK(esp_lv_adapter_start());
    return display;
}
