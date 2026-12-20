#include "amoled_qspi.h"

#include "bsp/esp-bsp.h"
#include "bsp/touch.h"
#include "esp_lvgl_port.h"

enum { DRAW_BUFFER_ROWS = 24 };

static void align_qspi_area(lv_event_t *event)
{
    lv_area_t *area = lv_event_get_param(event);
    area->x1 &= ~1;
    area->y1 &= ~1;
    area->x2 |= 1;
    area->y2 |= 1;
}

lv_display_t *board_start_qspi_display(lv_indev_t **touch)
{
    const lvgl_port_cfg_t port_config = ESP_LVGL_PORT_INIT_CONFIG();
    ESP_ERROR_CHECK(lvgl_port_init(&port_config));

    esp_lcd_panel_handle_t panel;
    esp_lcd_panel_io_handle_t io;
    bsp_display_config_t display_config = {0};
#ifdef ZENGADGET_AMOLED_2_16
    display_config.max_transfer_sz = BSP_LCD_H_RES * BSP_LCD_V_RES * sizeof(uint16_t);
#endif
    ESP_ERROR_CHECK(bsp_display_new(&display_config, &panel, &io));
    esp_lcd_touch_handle_t touch_panel;
#ifdef ZENGADGET_AMOLED_2_16
    const bsp_display_cfg_t touch_board_config = {.touch_flags = {.swap_xy = true, .mirror_y = true}};
    ESP_ERROR_CHECK(bsp_touch_new(&touch_board_config, &touch_panel));
#else
    ESP_ERROR_CHECK(bsp_touch_new(NULL, &touch_panel));
#endif

    const lvgl_port_display_cfg_t config = {
        .io_handle = io,
        .panel_handle = panel,
        .buffer_size = BSP_LCD_H_RES * DRAW_BUFFER_ROWS,
        .hres = BSP_LCD_H_RES,
        .vres = BSP_LCD_V_RES,
        .color_format = LV_COLOR_FORMAT_RGB565,
        .flags = {.buff_dma = true, .swap_bytes = true, .sw_rotate = true},
    };
    lv_display_t *display = lvgl_port_add_disp(&config);
    if (!display) return NULL;

    ESP_ERROR_CHECK(lvgl_port_lock(1000) ? ESP_OK : ESP_ERR_TIMEOUT);
    lv_display_add_event_cb(display, align_qspi_area, LV_EVENT_INVALIDATE_AREA, NULL);
    const lvgl_port_touch_cfg_t touch_config = {.disp = display, .handle = touch_panel};
    *touch = lvgl_port_add_touch(&touch_config);
    lvgl_port_unlock();
    return *touch ? display : NULL;
}
