#include "round_display.h"

#include <math.h>
#include <string.h>

#include "esp_heap_caps.h"
#include "esp_err.h"

enum { UNIT = 1 << 16 };
static lv_display_t *display;
static lv_indev_read_cb_t read_touch;
static void (*present)(const lv_area_t *);
static uint16_t *canvas;
static int32_t size;
static int32_t center;
static int32_t cosine = UNIT;
static int32_t sine;
static lv_area_t pending;
static bool has_pending;

static lv_area_t output_area(const lv_area_t *area)
{
    lv_area_t result = *area;
    if (cosine != UNIT || sine != 0) {
        result = (lv_area_t){size - 1, size - 1, 0, 0};
        const int32_t x[] = {area->x1, area->x2};
        const int32_t y[] = {area->y1, area->y2};
        for (int i = 0; i < 2; ++i) {
            for (int j = 0; j < 2; ++j) {
                int32_t dx = 2 * x[i] - (size - 1);
                int32_t dy = 2 * y[j] - (size - 1);
                int32_t px = (center + (dx * cosine - dy * sine) / 2) >> 16;
                int32_t py = (center + (dx * sine + dy * cosine) / 2) >> 16;
                result.x1 = LV_MIN(result.x1, px - 1);
                result.y1 = LV_MIN(result.y1, py - 1);
                result.x2 = LV_MAX(result.x2, px + 2);
                result.y2 = LV_MAX(result.y2, py + 2);
            }
        }
    }
    result.x1 = LV_MAX(0, result.x1 & ~1);
    result.y1 = LV_MAX(0, result.y1 & ~1);
    result.x2 = LV_MIN(size - 1, result.x2 | 1);
    result.y2 = LV_MIN(size - 1, result.y2 | 1);
    return result;
}

/* Keep the half-pixel center exact in Q17 and advance with two adds per pixel. */
void round_display_sample(uint16_t *dest, int32_t stride, const lv_area_t *area)
{
    if (cosine == UNIT && sine == 0) {
        size_t bytes = lv_area_get_width(area) * sizeof(*dest);
        for (int y = area->y1; y <= area->y2; ++y, dest += stride) {
            memcpy(dest, canvas + y * size + area->x1, bytes);
        }
        return;
    }
    for (int y = area->y1; y <= area->y2; ++y, dest += stride) {
        int32_t dx = 2 * area->x1 - (size - 1);
        int32_t dy = 2 * y - (size - 1);
        int32_t sx = 2 * center + dx * cosine + dy * sine + UNIT;
        int32_t sy = 2 * center - dx * sine + dy * cosine + UNIT;
        for (int x = area->x1; x <= area->x2; ++x) {
            unsigned column = sx >> 17;
            unsigned row = sy >> 17;
            uint16_t pixel = column < (unsigned)size && row < (unsigned)size ? canvas[row * size + column] : canvas[0];
            dest[x - area->x1] = pixel;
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
        memcpy(canvas + y * size + area->x1, pixels, row_bytes);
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
        present(&out);
    }
    lv_display_flush_ready(disp);
}

static void read_rotated_touch(lv_indev_t *indev, lv_indev_data_t *data)
{
    read_touch(indev, data);
    int32_t dx = 2 * data->point.x - (size - 1);
    int32_t dy = 2 * data->point.y - (size - 1);
    int32_t x = (2 * center + dx * cosine + dy * sine + UNIT) >> 17;
    int32_t y = (2 * center - dx * sine + dy * cosine + UNIT) >> 17;
    data->point.x = LV_CLAMP(0, x, size - 1);
    data->point.y = LV_CLAMP(0, y, size - 1);
}

void board_set_round_display_angle(int32_t angle_tenths)
{
    float radians = angle_tenths * (3.14159265358979323846f / 1800.0f);
    cosine = lroundf(cosf(radians) * UNIT);
    sine = lroundf(sinf(radians) * UNIT);
    lv_obj_invalidate(lv_display_get_screen_active(display));
}

void round_display_bind(lv_display_t *disp, lv_indev_t *touch, void (*present_frame)(const lv_area_t *))
{
    display = disp;
    present = present_frame;
    size = lv_display_get_horizontal_resolution(disp);
    ESP_ERROR_CHECK(size == lv_display_get_vertical_resolution(disp) && size % 2 == 0
                    ? ESP_OK : ESP_ERR_INVALID_ARG);
    center = (size - 1) * (UNIT / 2);
    canvas = heap_caps_calloc(size * size, sizeof(*canvas), MALLOC_CAP_SPIRAM);
    ESP_ERROR_CHECK(canvas ? ESP_OK : ESP_ERR_NO_MEM);
    lv_display_set_flush_cb(disp, flush_round);
    lv_display_set_flush_wait_cb(disp, NULL);
    read_touch = lv_indev_get_read_cb(touch);
    lv_indev_set_read_cb(touch, read_rotated_touch);
}
