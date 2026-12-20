#include "round_display.h"

#include <math.h>
#include <string.h>

#include "bsp/esp-bsp.h"
#include "bsp/touch.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

enum {
    WIDTH = BSP_LCD_H_RES,
    HEIGHT = BSP_LCD_V_RES,
    STRIP_ROWS = 8,
    UNIT = 1 << 16,
    CENTER_X = (WIDTH - 1) * (UNIT / 2),
    CENTER_Y = (HEIGHT - 1) * (UNIT / 2),
};

static esp_lcd_panel_handle_t panel;
static SemaphoreHandle_t transfer_done;
static lv_display_t *display;
static lv_indev_read_cb_t read_touch;
static uint16_t *canvas;
static uint16_t *strip[2];
static int32_t cosine = UNIT;
static int32_t sine;
static lv_area_t pending;
static bool has_pending;

static bool IRAM_ATTR color_done(esp_lcd_panel_io_handle_t io,
                                  esp_lcd_panel_io_event_data_t *event, void *context)
{
    BaseType_t wake = pdFALSE;
    xSemaphoreGiveFromISR(transfer_done, &wake);
    return wake == pdTRUE;
}

static lv_area_t output_area(const lv_area_t *area)
{
    lv_area_t result = *area;
    if (cosine != UNIT || sine != 0) {
        result = (lv_area_t){WIDTH - 1, HEIGHT - 1, 0, 0};
        const int32_t x[] = {area->x1, area->x2};
        const int32_t y[] = {area->y1, area->y2};
        for (int i = 0; i < 2; ++i) {
            for (int j = 0; j < 2; ++j) {
                int32_t dx = 2 * x[i] - (WIDTH - 1);
                int32_t dy = 2 * y[j] - (HEIGHT - 1);
                int32_t px = (CENTER_X + (dx * cosine - dy * sine) / 2) >> 16;
                int32_t py = (CENTER_Y + (dx * sine + dy * cosine) / 2) >> 16;
                result.x1 = LV_MIN(result.x1, px - 1);
                result.y1 = LV_MIN(result.y1, py - 1);
                result.x2 = LV_MAX(result.x2, px + 2);
                result.y2 = LV_MAX(result.y2, py + 2);
            }
        }
    }
    result.x1 = LV_MAX(0, result.x1 & ~1);
    result.y1 = LV_MAX(0, result.y1 & ~1);
    result.x2 = LV_MIN(WIDTH - 1, result.x2 | 1);
    result.y2 = LV_MIN(HEIGHT - 1, result.y2 | 1);
    return result;
}

/* Keep the half-pixel center exact in Q17 and advance with two adds per pixel. */
static void sample_strip(uint16_t *dest, const lv_area_t *area, int y, int end_y)
{
    for (; y < end_y; ++y) {
        int32_t dx = 2 * area->x1 - (WIDTH - 1);
        int32_t dy = 2 * y - (HEIGHT - 1);
        int32_t sx = 2 * CENTER_X + dx * cosine + dy * sine + UNIT;
        int32_t sy = 2 * CENTER_Y - dx * sine + dy * cosine + UNIT;
        for (int x = area->x1; x <= area->x2; ++x) {
            unsigned column = sx >> 17;
            unsigned row = sy >> 17;
            uint16_t pixel = column < WIDTH && row < HEIGHT ? canvas[row * WIDTH + column] : canvas[0];
            *dest++ = __builtin_bswap16(pixel);
            sx += 2 * cosine;
            sy -= 2 * sine;
        }
    }
}

static void flush_round(lv_display_t *disp, const lv_area_t *area, uint8_t *pixels)
{
    size_t row_bytes = lv_area_get_width(area) * sizeof(uint16_t);
    size_t stride = lv_display_get_buf_active(disp)->header.stride;
    for (int y = area->y1; y <= area->y2; ++y) {
        memcpy(canvas + y * WIDTH + area->x1, pixels, row_bytes);
        pixels += stride;
    }
    if (has_pending) {
        pending.x1 = LV_MIN(pending.x1, area->x1);
        pending.y1 = LV_MIN(pending.y1, area->y1);
        pending.x2 = LV_MAX(pending.x2, area->x2);
        pending.y2 = LV_MAX(pending.y2, area->y2);
    } else {
        pending = *area;
    }
    has_pending = !lv_display_flush_is_last(disp);
    if (!has_pending) {
        lv_area_t out = output_area(&pending);
        bool in_flight = false;
        unsigned buffer_index = 0;
        for (int y = out.y1; y <= out.y2; y += STRIP_ROWS) {
            int end_y = LV_MIN(y + STRIP_ROWS, out.y2 + 1);
            sample_strip(strip[buffer_index], &out, y, end_y);
            if (in_flight) xSemaphoreTake(transfer_done, portMAX_DELAY);
            esp_err_t result = esp_lcd_panel_draw_bitmap(panel, out.x1, y, out.x2 + 1, end_y,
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
    lv_display_flush_ready(disp);
}

static void read_rotated_touch(lv_indev_t *indev, lv_indev_data_t *data)
{
    read_touch(indev, data);
    int32_t dx = 2 * data->point.x - (WIDTH - 1);
    int32_t dy = 2 * data->point.y - (HEIGHT - 1);
    int32_t x = (2 * CENTER_X + dx * cosine + dy * sine + UNIT) >> 17;
    int32_t y = (2 * CENTER_Y - dx * sine + dy * cosine + UNIT) >> 17;
    data->point.x = LV_CLAMP(0, x, WIDTH - 1);
    data->point.y = LV_CLAMP(0, y, HEIGHT - 1);
}

void board_set_round_display_angle(int32_t angle_tenths)
{
    float radians = angle_tenths * (3.14159265358979323846f / 1800.0f);
    cosine = lroundf(cosf(radians) * UNIT);
    sine = lroundf(sinf(radians) * UNIT);
    lv_obj_invalidate(lv_display_get_screen_active(display));
}

lv_display_t *board_start_round_display(lv_indev_t **touch)
{
    const size_t strip_bytes = WIDTH * STRIP_ROWS * sizeof(uint16_t);
    canvas = heap_caps_calloc(WIDTH * HEIGHT, sizeof(uint16_t), MALLOC_CAP_SPIRAM);
    strip[0] = heap_caps_malloc(strip_bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    strip[1] = heap_caps_malloc(strip_bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    transfer_done = xSemaphoreCreateBinary();
    ESP_ERROR_CHECK(canvas && strip[0] && strip[1] && transfer_done ? ESP_OK : ESP_ERR_NO_MEM);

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
    display = esp_lv_adapter_register_display(&display_config);
    ESP_ERROR_CHECK(display ? ESP_OK : ESP_FAIL);
    lv_display_set_flush_cb(display, flush_round);
    lv_display_set_flush_wait_cb(display, NULL);

    const bsp_display_cfg_t touch_board = {.touch_flags = {.mirror_x = true, .mirror_y = true}};
    esp_lcd_touch_handle_t touch_panel;
    ESP_ERROR_CHECK(bsp_touch_new(&touch_board, &touch_panel));
    const esp_lv_adapter_touch_config_t touch_config = ESP_LV_ADAPTER_TOUCH_DEFAULT_CONFIG(display, touch_panel);
    *touch = esp_lv_adapter_register_touch(&touch_config);
    ESP_ERROR_CHECK(*touch ? ESP_OK : ESP_FAIL);
    read_touch = lv_indev_get_read_cb(*touch);
    lv_indev_set_read_cb(*touch, read_rotated_touch);
    ESP_ERROR_CHECK(bsp_display_brightness_init());
    ESP_ERROR_CHECK(esp_lv_adapter_start());
    return display;
}
