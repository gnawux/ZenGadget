#include "dashboard.h"

#include <inttypes.h>

#include "mock_data.h"
#include "quota_aquarium.h"

enum { PAGE_COUNT = 3 };

LV_IMAGE_DECLARE(zenmux_logo);

typedef struct {
    uint32_t background;
    uint32_t foreground;
    uint32_t secondary;
    uint32_t grid;
    uint32_t accent;
    uint32_t chart;
    uint32_t warning;
    quota_aquarium_palette_t aquarium;
} dashboard_palette_t;

static const dashboard_palette_t night = {
    .background = 0x0B111B, .foreground = 0xF0F5FA, .secondary = 0xA8B9CC,
    .grid = 0x263748, .accent = 0x62F4C3, .chart = 0x77BDFF, .warning = 0xFFBE70,
    .aquarium = {0x0B111B, 0x176575, 0x10343F, 0x79C8D4, 0xFFFFFF, 0x103E49, 0x142531},
};

static const dashboard_palette_t day = {
    .background = 0xD3ECFB, .foreground = 0x102F46, .secondary = 0x173950,
    .grid = 0x6C92AA, .accent = 0x0A415C, .chart = 0x146B95, .warning = 0x872F37,
    .aquarium = {0xD3ECFB, 0x65B6DC, 0x408DBD, 0x2275A8, 0xE8779A, 0x4A2038, 0x4A2038},
};

static const dashboard_palette_t *palette;

static struct {
    int32_t diameter;
    int32_t height;
    bool square_amoled;
    bool prism;
    bool rectangular;
    unsigned scenario;
    uint32_t started_at;
    void (*request_refresh)(void);
    void (*request_setup)(void);
    dashboard_live_status_t live_status;
    bool live_data_stale;
    dashboard_snapshot_t live_data;
    lv_obj_t *screen;
    lv_obj_t *battery;
    lv_obj_t *battery_fill;
    lv_obj_t *battery_charge;
    lv_obj_t *battery_percent;
    lv_obj_t *scenario_labels[PAGE_COUNT];
    lv_obj_t *quota;
    lv_obj_t *reset;
    lv_obj_t *weekly;
    lv_obj_t *balance;
    lv_obj_t *today;
    lv_obj_t *chart;
    lv_chart_series_t *series;
    lv_obj_t *chart_missing;
    lv_obj_t *chart_range;
    lv_obj_t *total;
    lv_obj_t *peak;
} ui;

static int32_t scaled(int32_t design_px)
{
    return design_px * ui.diameter / 480;
}

static void place(lv_obj_t *obj, int32_t center_x, int32_t center_y)
{
    lv_obj_align(obj, LV_ALIGN_CENTER, scaled(center_x - 240), (center_y - 240) * ui.height / 480);
}

static lv_obj_t *label(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t color,
                       int32_t center_x, int32_t center_y)
{
    lv_obj_t *obj = lv_label_create(parent);
    lv_label_set_text(obj, text);
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
    place(obj, center_x, center_y);
    return obj;
}

static lv_obj_t *battery_block(lv_obj_t *parent, int32_t width, int32_t height, uint32_t color)
{
    lv_obj_t *block = lv_obj_create(parent);
    lv_obj_remove_style_all(block);
    lv_obj_remove_flag(block, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(block, scaled(width), scaled(height));
    lv_obj_set_style_radius(block, scaled(5), 0);
    lv_obj_set_style_bg_color(block, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(block, LV_OPA_COVER, 0);
    return block;
}

static void create_battery(void)
{
    ui.battery = lv_obj_create(ui.screen);
    lv_obj_remove_style_all(ui.battery);
    lv_obj_remove_flag(ui.battery, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *track;
    if (ui.rectangular) {
        lv_obj_set_size(ui.battery, scaled(74), scaled(57));
        place(ui.battery, 426, 94);
        track = battery_block(ui.battery, 56, 19, 0x263746);
        lv_obj_align(track, LV_ALIGN_TOP_LEFT, scaled(5), 0);
        lv_obj_t *cap = battery_block(ui.battery, 5, 8, palette->secondary);
        lv_obj_align(cap, LV_ALIGN_TOP_LEFT, scaled(63), scaled(5));
        ui.battery_fill = battery_block(track, 0, 19, 0x84D6C2);
        lv_obj_align(ui.battery_fill, LV_ALIGN_LEFT_MID, 0, 0);
    } else {
        lv_obj_set_size(ui.battery, scaled(44), scaled(106));
        place(ui.battery, 427, 249);
        lv_obj_t *cap = battery_block(ui.battery, 7, 4, palette->secondary);
        lv_obj_align(cap, LV_ALIGN_TOP_MID, 0, 0);
        track = battery_block(ui.battery, 13, 71, 0x263746);
        lv_obj_align(track, LV_ALIGN_TOP_MID, 0, scaled(6));
        ui.battery_fill = battery_block(track, 13, 0, 0x84D6C2);
        lv_obj_align(ui.battery_fill, LV_ALIGN_BOTTOM_MID, 0, 0);
    }

    ui.battery_charge = lv_label_create(track);
    lv_label_set_text(ui.battery_charge, LV_SYMBOL_CHARGE);
    lv_obj_set_style_text_font(ui.battery_charge, LV_FONT_DEFAULT, 0);
    lv_obj_set_style_text_color(ui.battery_charge, lv_color_hex(palette->foreground), 0);
    lv_obj_set_style_bg_color(ui.battery_charge, lv_color_hex(0x263746), 0);
    lv_obj_set_style_bg_opa(ui.battery_charge, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(ui.battery_charge, scaled(3), 0);
    lv_obj_set_style_pad_hor(ui.battery_charge, scaled(2), 0);
    lv_obj_align(ui.battery_charge, LV_ALIGN_CENTER, 0, 0);
    ui.battery_percent = lv_label_create(ui.battery);
    lv_obj_set_style_text_font(ui.battery_percent, ui.rectangular ? &lv_font_montserrat_20 : LV_FONT_DEFAULT, 0);
    lv_obj_align(ui.battery_percent, LV_ALIGN_TOP_MID, 0, scaled(ui.rectangular ? 24 : 82));
}

void dashboard_set_battery(int percent, bool charging)
{
    if (percent < 0 || percent > 100) {
        if (ui.battery) lv_obj_add_flag(ui.battery, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    if (!ui.battery) create_battery();
    lv_obj_remove_flag(ui.battery, LV_OBJ_FLAG_HIDDEN);
    bool low = percent <= 20;
    lv_color_t fill = lv_color_hex(low ? 0xFF6875 : 0x84D6C2);
    lv_obj_set_style_bg_color(ui.battery_fill, fill, 0);
    if (ui.rectangular) lv_obj_set_width(ui.battery_fill, (scaled(56) * percent + 50) / 100);
    else lv_obj_set_height(ui.battery_fill, (scaled(71) * percent + 50) / 100);
    lv_label_set_text_fmt(ui.battery_percent, "%d%%", percent);
    lv_obj_set_style_text_color(ui.battery_percent, low ? fill : lv_color_hex(palette->foreground), 0);
    if (charging) lv_obj_remove_flag(ui.battery_charge, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(ui.battery_charge, LV_OBJ_FLAG_HIDDEN);
}

static void page_heading(lv_obj_t *page, const char *title, int32_t center_y)
{
    lv_obj_t *heading = lv_obj_create(page);
    lv_obj_remove_style_all(heading);
    lv_obj_remove_flag(heading, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(heading, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(heading, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(heading, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(heading, scaled(8), 0);
    place(heading, ui.rectangular ? 222 : 240, ui.rectangular ? 94 : center_y);

    lv_obj_t *logo = lv_image_create(heading);
    lv_image_set_src(logo, &zenmux_logo);
    lv_obj_set_size(logo, scaled(64), scaled(64));
    lv_image_set_inner_align(logo, LV_IMAGE_ALIGN_CONTAIN);
    lv_obj_set_style_image_recolor(logo, lv_color_hex(palette->foreground), 0);
    lv_obj_set_style_image_recolor_opa(logo, LV_OPA_COVER, 0);

    lv_obj_t *text = lv_label_create(heading);
    lv_label_set_text(text, title);
    lv_obj_set_style_text_font(text, &lv_font_montserrat_26, 0);
    lv_obj_set_style_text_color(text, lv_color_hex(palette->foreground), 0);
    lv_obj_set_style_text_align(text, LV_TEXT_ALIGN_LEFT, 0);
}

static const dashboard_snapshot_t *current_data(void)
{
    return ui.request_refresh ? &ui.live_data : &mock_scenarios[ui.prism ? 0 : ui.scenario].data;
}

static bool data_is_stale(void)
{
    return ui.request_refresh ? ui.live_data_stale : !ui.prism && mock_scenarios[ui.scenario].stale;
}

static void refresh_countdown(lv_timer_t *timer)
{
    (void)timer;
    const dashboard_snapshot_t *snapshot = current_data();
    if (ui.prism && !snapshot->has_five_hour) {
        lv_label_set_text(ui.reset, "");
        return;
    }
    if (snapshot->window == WINDOW_UNKNOWN || data_is_stale()) {
        lv_label_set_text(ui.reset, "Reset time unavailable");
    } else if (snapshot->window == WINDOW_NOT_STARTED) {
        lv_label_set_text(ui.reset, "Window not started");
    } else {
        uint32_t elapsed = lv_tick_elaps(ui.started_at) / 1000;
        if (elapsed >= snapshot->reset_seconds) {
            lv_label_set_text(ui.reset, "Awaiting next window");
        } else {
            unsigned remaining = snapshot->reset_seconds - elapsed;
            if (ui.prism) {
                lv_label_set_text_fmt(ui.reset, "Resets in %02u:%02u",
                                      remaining / 3600, remaining / 60 % 60);
            } else {
                lv_label_set_text_fmt(ui.reset, "Resets in %02u:%02u:%02u",
                                      remaining / 3600, remaining / 60 % 60, remaining % 60);
            }
        }
    }
}

static void set_money(lv_obj_t *obj, bool available, uint32_t cents)
{
    if (available) {
        lv_label_set_text_fmt(obj, "$%" PRIu32 ".%02" PRIu32, cents / 100, cents % 100);
    } else {
        lv_label_set_text(obj, "--");
    }
}

static void refresh_status_labels(void)
{
    bool stale = data_is_stale();
    bool live = ui.request_refresh != NULL;
    if (ui.prism && !live) return;
    unsigned page_count = ui.prism ? 1 : PAGE_COUNT;
    for (unsigned page = 0; page < page_count; ++page) {
        uint32_t color = stale ? palette->warning : palette->secondary;
        if (live) {
            static const char *const labels[] = {
                [DASHBOARD_LIVE_IDLE] = "ZenMux: Tap to sync",
                [DASHBOARD_LIVE_REFRESHING] = "ZenMux: Syncing",
                [DASHBOARD_LIVE_READY] = "ZenMux: Refresh",
                [DASHBOARD_LIVE_PARTIAL] = "PARTIAL: RETRY",
                [DASHBOARD_LIVE_STALE] = "STALE: RETRY",
                [DASHBOARD_LIVE_ERROR] = "OFFLINE: RETRY",
                [DASHBOARD_LIVE_USB_SETUP] = "USB SETUP",
                [DASHBOARD_LIVE_SETUP_FAILED] = "SETUP FAILED",
            };
            const char *text = labels[ui.live_status];
            if (ui.prism && (ui.live_status == DASHBOARD_LIVE_IDLE || ui.live_status == DASHBOARD_LIVE_READY)) {
                text = "ZenMux: Live";
            }
            lv_label_set_text(ui.scenario_labels[page], text);
            if (ui.live_status == DASHBOARD_LIVE_PARTIAL || ui.live_status == DASHBOARD_LIVE_ERROR ||
                ui.live_status == DASHBOARD_LIVE_SETUP_FAILED) {
                color = palette->warning;
            }
        } else {
            lv_label_set_text_fmt(ui.scenario_labels[page], "MOCK: %s", mock_scenarios[ui.scenario].name);
        }
        lv_obj_set_style_text_color(ui.scenario_labels[page], lv_color_hex(color), 0);
    }
}

static void refresh_dashboard(void)
{
    const dashboard_snapshot_t *snapshot = current_data();
    bool stale = data_is_stale();
    bool live = ui.request_refresh != NULL;
    bool low_quota = snapshot->has_five_hour && snapshot->five_hour_percent < 10;
    uint32_t quota_color = stale ? palette->secondary : (low_quota ? palette->warning : palette->accent);
    refresh_status_labels();
    quota_aquarium_set(snapshot->has_five_hour, snapshot->five_hour_percent);
    lv_obj_set_style_text_color(ui.quota, lv_color_hex(quota_color), 0);
    if (snapshot->has_five_hour) {
        lv_label_set_text_fmt(ui.quota, "%u%%", snapshot->five_hour_percent);
    } else {
        lv_label_set_text(ui.quota, "--");
    }
    refresh_countdown(NULL);
    if (ui.prism) return;

    bool low_week = snapshot->has_seven_day && !stale && snapshot->seven_day_percent <= 10;
    lv_obj_set_style_text_color(ui.weekly, lv_color_hex(low_week ? palette->warning : palette->secondary), 0);
    if (snapshot->has_seven_day) {
        lv_label_set_text_fmt(ui.weekly, "7-day: %u%% left%s", snapshot->seven_day_percent, low_week ? "  LOW" : "");
    } else {
        lv_label_set_text(ui.weekly, "7-day quota unavailable");
    }
    set_money(ui.balance, snapshot->has_balance, snapshot->balance_cents);
    set_money(ui.today, snapshot->has_cost, snapshot->today_cents);

    if (!snapshot->request_buckets) {
        lv_obj_add_flag(ui.chart, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(ui.chart_range, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(ui.chart_missing, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(ui.total, live ? "-- reported" : "-- total");
        lv_label_set_text(ui.peak, live ? "-- peak / 1h" : "-- peak / 2h");
        return;
    }

    uint64_t total = 0;
    int32_t peak = 0;
    lv_chart_set_point_count(ui.chart, (uint16_t)snapshot->request_buckets);
    for (unsigned bucket = 0; bucket < snapshot->request_buckets; ++bucket) {
        int32_t count = snapshot->requests[bucket];
        if (count == UNKNOWN_REQUEST_COUNT) {
            lv_chart_set_series_value_by_id(ui.chart, ui.series, bucket, LV_CHART_POINT_NONE);
            continue;
        }
        total += count;
        if (count > peak) {
            peak = count;
        }
        lv_chart_set_series_value_by_id(ui.chart, ui.series, bucket, count);
    }
    int32_t ceiling = peak > INT32_MAX - 10 ? INT32_MAX : (peak / 10 + 1) * 10;
    lv_chart_set_axis_range(ui.chart, LV_CHART_AXIS_PRIMARY_Y, 0, ceiling);
    lv_chart_set_series_color(ui.chart, ui.series, lv_color_hex(stale ? palette->secondary : palette->chart));
    lv_chart_refresh(ui.chart);
    lv_obj_remove_flag(ui.chart, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(ui.chart_range, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui.chart_missing, LV_OBJ_FLAG_HIDDEN);
    if (live) {
        lv_label_set_text(ui.chart_range, "24h ending at last report");
    } else {
        lv_label_set_text_fmt(ui.chart_range, "24h ago     0-%" PRId32 " / 2h     Now", ceiling);
    }
    lv_label_set_text_fmt(ui.total, "%" PRIu64 " %s", total, live ? "reported" : "total");
    lv_label_set_text_fmt(ui.peak, "%" PRId32 " peak / %s", peak, live ? "1h" : "2h");
}

static void next_scenario(lv_event_t *event)
{
    (void)event;
    if (ui.request_refresh) {
        ui.request_refresh();
        return;
    }
    ui.scenario = (ui.scenario + 1) % MOCK_SCENARIO_COUNT;
    ui.started_at = lv_tick_get();
    refresh_dashboard();
}

static void hold_status(lv_event_t *event)
{
    (void)event;
    if (ui.request_setup) ui.request_setup();
}

void dashboard_set_setup_action(void (*request_setup)(void))
{
    ui.request_setup = request_setup;
}

static lv_obj_t *make_page(lv_obj_t *pager, unsigned index)
{
    lv_dir_t directions = LV_DIR_NONE;
    if (index > 0) {
        directions |= LV_DIR_LEFT;
    }
    if (index + 1 < PAGE_COUNT) {
        directions |= LV_DIR_RIGHT;
    }
    lv_obj_t *page = lv_tileview_add_tile(pager, index, 0, directions);
    lv_obj_set_scroll_dir(page, LV_DIR_NONE);
    lv_obj_remove_flag(page, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *scenario_button = lv_button_create(page);
    lv_obj_remove_style_all(scenario_button);
    lv_obj_set_size(scenario_button, scaled(240), scaled(44));
    place(scenario_button, 240, ui.rectangular || index == 0 ? 47 : 76);
    lv_obj_add_event_cb(scenario_button, next_scenario, LV_EVENT_SHORT_CLICKED, NULL);
    if (ui.request_setup) lv_obj_add_event_cb(scenario_button, hold_status, LV_EVENT_LONG_PRESSED, NULL);
    ui.scenario_labels[index] = lv_label_create(scenario_button);
    lv_obj_set_style_text_font(ui.scenario_labels[index], &lv_font_montserrat_20, 0);
    lv_obj_center(ui.scenario_labels[index]);

    for (unsigned dot = 0; dot < PAGE_COUNT; ++dot) {
        lv_obj_t *marker = lv_obj_create(page);
        lv_obj_remove_style_all(marker);
        lv_obj_remove_flag(marker, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_size(marker, scaled(8), scaled(8));
        lv_obj_set_style_radius(marker, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_opa(marker, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(marker, lv_color_hex(dot == index ? palette->foreground : palette->grid), 0);
        place(marker, 222 + (int32_t)dot * 18, ui.rectangular || index == 0 ? 457 : 414);
    }
    return page;
}

static void create_quota(lv_obj_t *page, lv_obj_t *pager)
{
    quota_aquarium_create(page, pager, &palette->aquarium, ui.rectangular);
    page_heading(page, "5-HOUR\nQUOTA", 94);
    ui.quota = label(page, "", &lv_font_montserrat_48, palette->accent, 240, 155);
    label(page, "remaining", &lv_font_montserrat_20, palette->secondary, 240, 195);
    ui.reset = label(page, "", &lv_font_montserrat_26, palette->foreground, 240, 235);
    ui.weekly = label(page, "", &lv_font_montserrat_20, palette->secondary, 240, 275);
}

static void create_account(lv_obj_t *page)
{
    page_heading(page, "PAYGO\nACCOUNT", 130);
    label(page, "Available balance", &lv_font_montserrat_20, palette->secondary, 240, 181);
    ui.balance = label(page, "", &lv_font_montserrat_48, palette->accent, 240, 226);
    label(page, ui.request_refresh ? "Billing-day charges" : "Today's charges",
          &lv_font_montserrat_20, palette->secondary, 240, 298);
    ui.today = label(page, "", &lv_font_montserrat_36, palette->foreground, 240, 339);
}

static void create_trend(lv_obj_t *page)
{
    page_heading(page, "REQUESTS\nLAST 24H", 120);
    ui.chart = lv_chart_create(page);
    int32_t chart_height = ui.square_amoled ? 176 : ui.rectangular ? 220 : 144;
    lv_obj_set_size(ui.chart, scaled(ui.rectangular ? 406 : 316), scaled(chart_height));
    place(ui.chart, 240, 226);
    lv_obj_remove_flag(ui.chart, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_all(ui.chart, scaled(6), 0);
    lv_obj_set_style_bg_color(ui.chart, lv_color_hex(palette->background), 0);
    lv_obj_set_style_border_width(ui.chart, 0, 0);
    lv_obj_set_style_line_color(ui.chart, lv_color_hex(palette->grid), LV_PART_MAIN);
    lv_obj_set_style_line_width(ui.chart, scaled(3), LV_PART_ITEMS);
    lv_obj_set_style_size(ui.chart, scaled(6), scaled(6), LV_PART_INDICATOR);
    lv_chart_set_type(ui.chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(ui.chart, MOCK_REQUEST_BUCKETS);
    lv_chart_set_div_line_count(ui.chart, 4, 0);
    ui.series = lv_chart_add_series(ui.chart, lv_color_hex(palette->chart), LV_CHART_AXIS_PRIMARY_Y);
    ui.chart_missing = label(page, "No request data", &lv_font_montserrat_26, palette->secondary, 240, 226);
    ui.chart_range = label(page, "", &lv_font_montserrat_20, palette->secondary, 240, 316);
    ui.total = label(page, "", &lv_font_montserrat_20, palette->foreground, ui.rectangular ? 130 : 154, 361);
    ui.peak = label(page, "", &lv_font_montserrat_20, palette->foreground, ui.rectangular ? 350 : 318, 361);
}

void dashboard_use_square_amoled(void)
{
    ui.square_amoled = true;
}

void dashboard_use_prism(void)
{
    ui.prism = true;
}

void dashboard_prism_button(bool held)
{
    if (held) {
        if (ui.request_setup) ui.request_setup();
        return;
    }
    if (ui.request_refresh) {
        ui.request_refresh();
        return;
    }
    static const unsigned levels[] = {68, 100, 50, 10, 0};
    ui.scenario = (ui.scenario + 1) % (sizeof(levels) / sizeof(levels[0]));
    unsigned percent = levels[ui.scenario];
    lv_label_set_text_fmt(ui.quota, "%u%%", percent);
    lv_obj_set_style_text_color(ui.quota, lv_color_hex(percent < 10 ? palette->warning : palette->accent), 0);
    quota_aquarium_set(true, percent);
}

static void create_prism_quota(void)
{
    bool live = ui.request_refresh != NULL;
    lv_obj_set_style_bg_color(ui.screen, lv_color_hex(palette->background), 0);
    quota_aquarium_create(ui.screen, NULL, &palette->aquarium, true);
    if (live) {
        ui.scenario_labels[0] = label(ui.screen, "", LV_FONT_DEFAULT, palette->secondary, 240, 22);
    }
    label(ui.screen, "5-HOUR QUOTA", &lv_font_montserrat_20, palette->foreground, 240, live ? 53 : 36);
    ui.quota = label(ui.screen, "", &lv_font_montserrat_36, palette->accent, 240, live ? 101 : 87);
    ui.reset = label(ui.screen, "", &lv_font_montserrat_20, palette->foreground, 240, live ? 143 : 135);
    ui.started_at = lv_tick_get();
    refresh_dashboard();
    lv_timer_create(refresh_countdown, 1000, NULL);
}

void dashboard_create_live(lv_display_t *display, void (*request_refresh)(void))
{
    ui.request_refresh = request_refresh;
    ui.diameter = lv_display_get_horizontal_resolution(display);
    ui.height = lv_display_get_vertical_resolution(display);
    ui.rectangular = ui.square_amoled || ui.height > ui.diameter;
    palette = ui.prism || (!ui.rectangular && ui.diameter == 480) ? &day : &night;
    ui.screen = lv_display_get_screen_active(display);
    if (ui.prism) {
        create_prism_quota();
        return;
    }
    lv_obj_t *pager = lv_tileview_create(ui.screen);
    lv_obj_set_scrollbar_mode(pager, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_bg_color(pager, lv_color_hex(palette->background), 0);
    lv_obj_set_style_bg_opa(pager, LV_OPA_COVER, 0);

    create_quota(make_page(pager, 0), pager);
    create_account(make_page(pager, 1));
    create_trend(make_page(pager, 2));
    lv_tileview_set_tile_by_index(pager, 0, 0, LV_ANIM_OFF);
    ui.started_at = lv_tick_get();
    refresh_dashboard();
    lv_timer_create(refresh_countdown, 1000, NULL);
}

void dashboard_create(lv_display_t *display)
{
    dashboard_create_live(display, NULL);
}

void dashboard_set_live_status(dashboard_live_status_t status, const dashboard_snapshot_t *data)
{
    ui.live_status = status;
    quota_aquarium_set_syncing(status == DASHBOARD_LIVE_REFRESHING && !ui.prism);
    if (status == DASHBOARD_LIVE_REFRESHING && !data) {
        refresh_status_labels();
        return;
    }
    if (status == DASHBOARD_LIVE_STALE) {
        ui.live_data_stale = true;
    }
    if (data) {
        ui.live_data = *data;
        ui.live_data_stale = false;
        ui.started_at = lv_tick_get();
    }
    refresh_dashboard();
}
