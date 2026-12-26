#include "quota_aquarium.h"

#include <math.h>

enum {
    tank_size = 400, center = 200, swim_radius = 155, floor_y = center + swim_radius,
    TAP_DURATION_MS = 700, TAP_MAX_WAVE_PX = 4,
};
static const float pi = 3.14159265f;

static struct {
    lv_obj_t *water;
    lv_draw_buf_t *water_buffer;
    lv_obj_t *mascot;
    lv_obj_t *page;
    lv_obj_t *pager;
    const quota_aquarium_palette_t *palette;
    int32_t diameter;
    int32_t height;
    bool rectangular;
    bool available;
    bool syncing;
    bool has_heading;
    float level;
    float line;
    float wave;
    float phase;
    float x;
    float y;
    float heading;
    float facing;
    float mood;
    float kick;
    float tap_wave;
    float tap_recoil;
    uint32_t tap_started_at;
    bool tapping;
    bool tap_needs_heading;
    int32_t sprite_size;
    uint32_t last_frame;
    unsigned frames;
} tank;

static float clamp(float value, float min, float max)
{
    return fmaxf(min, fminf(max, value));
}

static float smooth(float from, float to, float value)
{
    float fraction = clamp((value - from) / (to - from), 0, 1);
    return fraction * fraction * (3 - 2 * fraction);
}

static float pulse(float phase, float start, float peak, float end)
{
    return smooth(start, peak, phase) * (1 - smooth(peak, end, phase));
}

static int32_t pixels(float units)
{
    return lroundf(units * tank.diameter / tank_size);
}

static int32_t rows(float units)
{
    return lroundf(units * tank.height / tank_size);
}

static float cap_area(float line)
{
    float offset = (line - center) / center;
    return acosf(offset) - offset * sqrtf(1 - offset * offset);
}

static float waterline(float level)
{
    float top = 132;
    float bottom = 392;
    if (tank.rectangular) return bottom - (bottom - top) * level;
    float dry = cap_area(bottom);
    float target = dry + (cap_area(top) - dry) * level;
    for (unsigned iteration = 0; iteration < 12; ++iteration) {
        float middle = (top + bottom) / 2;
        if (cap_area(middle) > target) {
            top = middle;
        } else {
            bottom = middle;
        }
    }
    return (top + bottom) / 2;
}

static void fill(lv_layer_t *layer, lv_area_t coords, lv_color_t color, int32_t radius)
{
    if (coords.y1 > coords.y2 || coords.x1 > coords.x2 ||
        coords.y2 < layer->_clip_area.y1 || coords.y1 > layer->_clip_area.y2 ||
        coords.x2 < layer->_clip_area.x1 || coords.x1 > layer->_clip_area.x2) {
        return;
    }
    lv_draw_rect_dsc_t rect;
    lv_draw_rect_dsc_init(&rect);
    rect.bg_color = color;
    rect.radius = radius;
    lv_draw_rect(layer, &rect, &coords);
}

static void paint_water(bool surface_only)
{
    if (!tank.water_buffer) {
        return;
    }
    float scale = (float)tank.diameter / tank_size;
    float mid = tank.diameter * .5f;
    float height_scale = (float)tank.height / tank_size;
    float line = tank.line * height_scale;
    float amplitude = (.7f + 3.2f * sqrtf(tank.level)) * height_scale;
    int32_t tap_margin = tank.pager ? 0 : TAP_MAX_WAVE_PX;
    int32_t top = LV_MAX(0, (int32_t)floorf(line - amplitude - 2) - tap_margin);
    int32_t bottom = LV_MIN(tank.height - 1, (int32_t)ceilf(line + amplitude + 2) + tap_margin);
    int32_t first = surface_only ? top : 0;
    int32_t last = surface_only ? bottom : tank.height - 1;
    lv_color_t sky = lv_color_hex(tank.palette->sky);
    lv_color_t rim = lv_color_hex(tank.palette->rim);
    lv_color_t shallow = lv_color_hex(tank.palette->shallow);
    lv_color_t deep = lv_color_hex(tank.palette->deep);
    uint16_t dry = lv_color_to_u16(sky);

    for (int32_t row = first; row <= last; ++row) {
        uint16_t *dest = lv_draw_buf_goto_xy(tank.water_buffer, 0, row);
        if (row < top) {
            for (int32_t column = 0; column < tank.diameter; ++column) dest[column] = dry;
            continue;
        }
        float offset = row + .5f - mid;
        float outer = tank.rectangular ? mid + 1 : sqrtf((mid + .5f) * (mid + .5f) - offset * offset);
        float inner = tank.rectangular ? outer : sqrtf(fmaxf(0, (mid - .5f) * (mid - .5f) - offset * offset));
        float depth = clamp((row + .5f - line) / (tank.height - line), 0, 1);
        lv_color_t water = lv_color_mix(deep, shallow, (uint8_t)(255 * depth));
        uint16_t wet = lv_color_to_u16(water);
        bool wave_band = row >= top && row <= bottom;
        int32_t wet_start = tank.rectangular ? 0 : (int32_t)floorf(mid - .5f - inner) + 1;
        int32_t wet_end = tank.diameter - wet_start;
        for (int32_t column = 0; column < tank.diameter; ++column) {
            if (!wave_band && column == wet_start && wet_start < wet_end) {
                for (; column < wet_end; ++column) dest[column] = wet;
                --column;
                continue;
            }
            float side = fabsf(column + .5f - mid);
            if (side >= outer) {
                dest[column] = dry;
            } else if (!wave_band && side < inner) {
                dest[column] = wet;
            } else {
                float coverage = tank.rectangular ? 1 : clamp(mid + .5f - sqrtf(side * side + offset * offset), 0, 1);
                lv_color_t color = water;
                if (wave_band) {
                    float wave = line + amplitude * sinf((column + .5f) * .029f / scale + tank.wave);
                    if (tank.tap_wave != 0) wave += tank.tap_wave * sinf(pi * (column + .5f) / tank.diameter);
                    float surface = row + .5f - wave;
                    coverage = fminf(coverage, clamp(surface + .5f, 0, 1));
                    color = lv_color_mix(rim, water, (uint8_t)(210 * clamp(1.5f - fabsf(surface), 0, 1)));
                }
                dest[column] = lv_color_to_u16(lv_color_mix(color, sky, (uint8_t)(255 * coverage)));
            }
        }
    }
    lv_area_t band = {0, first, tank.diameter - 1, last};
    lv_draw_buf_flush_cache(tank.water_buffer, &band);
}

typedef struct {
    int32_t x;
    int32_t y;
    float cosine;
    float sine;
    float width;
    float length;
} pose_t;

static lv_point_precise_t point(const pose_t *pose, float x, float y)
{
    x *= pose->width;
    y *= pose->length;
    return (lv_point_precise_t){pose->x + pixels(x * pose->cosine - y * pose->sine),
                                pose->y + pixels(x * pose->sine + y * pose->cosine)};
}

static void disc(lv_layer_t *layer, lv_point_precise_t center_point, float radius, lv_color_t color)
{
    int32_t size = LV_MAX(1, pixels(radius));
    fill(layer, (lv_area_t){center_point.x - size, center_point.y - size,
                            center_point.x + size, center_point.y + size}, color, LV_RADIUS_CIRCLE);
}

static void stroke(lv_layer_t *layer, lv_point_precise_t start, lv_point_precise_t end,
                   float width, lv_color_t color)
{
    if (start.x == end.x && start.y == end.y) {
        return;
    }
    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.p1 = start;
    line.p2 = end;
    line.color = color;
    line.width = LV_MAX(1, pixels(width));
    line.round_start = 1;
    line.round_end = 1;
    lv_draw_line(layer, &line);
}

static void draw_mascot(lv_event_t *event)
{
    lv_area_t area;
    lv_obj_get_coords(tank.mascot, &area);
    lv_layer_t *layer = lv_event_get_layer(event);
    float rotation = tank.facing + pi / 2;
    pose_t pose = {(area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2, cosf(rotation), sinf(rotation),
                   1 - .22f * tank.mood - .07f * tank.kick - .13f * tank.tap_recoil,
                   1 - .29f * tank.mood + .07f * tank.kick - .16f * tank.tap_recoil};
    lv_color_t body = lv_color_hex(tank.palette->body);
    for (int arm = 0; arm < 5; ++arm) {
        int side = arm - 2;
        float phase = fmodf(tank.phase + 1 - arm * .018f, 1);
        float spread = pulse(phase, .04f, .23f, .44f) * (1 - .88f * tank.mood) * (1 - tank.tap_recoil);
        float end_x = side * (6 + 9 * spread + 2 * tank.mood);
        float end_y = 34 - fabsf((float)side) * (4 + 5 * spread) - 6 * tank.mood;
        lv_point_precise_t base = point(&pose, side * 7, 0);
        lv_point_precise_t bend = point(&pose, side * (6 + 4 * spread), end_y * .62f);
        lv_point_precise_t tip = point(&pose, end_x, end_y);
        stroke(layer, base, bend, 8 * pose.width, body);
        stroke(layer, bend, tip, 5 * pose.width, body);
    }
    disc(layer, point(&pose, 0, 0), 17 * pose.width, body);
    disc(layer, point(&pose, 0, -10), 21 * pose.width, body);
    lv_color_t eyes = lv_color_hex(tank.mood > .5f ? tank.palette->sad_eyes : tank.palette->eyes);
    for (int side = -1; side <= 1; side += 2) {
        if (tank.tap_recoil > .55f) {
            stroke(layer, point(&pose, side * 7, -13), point(&pose, side * 12, -13), 3, eyes);
        } else if (tank.mood > .5f) {
            stroke(layer, point(&pose, side * 6, -12), point(&pose, side * 13, -9), 3, eyes);
        } else {
            disc(layer, point(&pose, side * 9, -13), 3.5f * pose.width, eyes);
        }
    }
    if (tank.mood > .5f) {
        stroke(layer, point(&pose, -3, -2), point(&pose, 0, -4), 2, eyes);
        stroke(layer, point(&pose, 0, -4), point(&pose, 3, -2), 2, eyes);
    }
}

static float swim_width(float depth)
{
    if (tank.rectangular) return swim_radius;
    float offset = depth - center;
    return sqrtf(fmaxf(0, swim_radius * swim_radius - offset * offset));
}

static float random_fraction(void)
{
    return lv_rand(0, 10000) / 10000.0f;
}

static void choose_tap_heading(float ceiling, float floor)
{
    const float turn = 2.1f;
    float clockwise = tank.facing + turn;
    float counterclockwise = tank.facing - turn;
    float inward_x = center - tank.x;
    float inward_y = (ceiling + floor) * .5f - tank.y;
    float clockwise_room = cosf(clockwise) * inward_x + sinf(clockwise) * inward_y;
    float counterclockwise_room = cosf(counterclockwise) * inward_x + sinf(counterclockwise) * inward_y;
    tank.heading = clockwise_room >= counterclockwise_room ? clockwise : counterclockwise;
    tank.has_heading = true;
}

static void move_mascot(float ceiling, float floor, float mobility, float step, float turn_rate, float burst_speed)
{
    tank.y = clamp(tank.y, ceiling, floor);
    float width = swim_width(tank.y);
    tank.x = clamp(tank.x, center - width, center + width);
    if (mobility > 0 && !tank.has_heading) {
        tank.heading = 2 * pi * random_fraction();
        tank.has_heading = true;
    }
    float target = mobility > 0 || (!tank.pager && tank.has_heading) ? tank.heading : -pi / 2 - .2f;
    float delta = atan2f(sinf(target - tank.facing), cosf(target - tank.facing));
    tank.facing += clamp(delta, -turn_rate * step, turn_rate * step);
    if (mobility == 0 || fabsf(delta) > .08f) {
        return;
    }

    float distance = step * mobility * (14 + 11 * tank.kick + burst_speed);
    float direction_x = cosf(tank.heading);
    float direction_y = sinf(tank.heading);
    float offset_x = tank.x - center;
    float offset_y = tank.y - center;
    float projection = offset_x * direction_x + offset_y * direction_y;
    float wall = -projection + sqrtf(fmaxf(0, projection * projection + swim_radius * swim_radius -
                                          offset_x * offset_x - offset_y * offset_y));
    if (tank.rectangular) {
        float side = direction_x == 0 ? INFINITY : (copysignf(swim_radius, direction_x) - offset_x) / direction_x;
        float floor_distance = direction_y <= 0 ? INFINITY : (floor - tank.y) / direction_y;
        wall = fminf(side, floor_distance);
    }
    float surface = direction_y < 0 ? (ceiling - tank.y) / direction_y : INFINITY;
    float edge = fmaxf(0, fminf(wall, surface));
    float travel = fminf(distance, edge);
    tank.x += travel * direction_x;
    tank.y += travel * direction_y;
    if (distance > edge) {
        float depth = ceiling + (floor - ceiling) * (.23f + .54f * random_fraction());
        float across = center + (random_fraction() - .5f) * swim_width(depth);
        tank.heading = atan2f(depth - tank.y, across - tank.x);
    }
}

static void animate(lv_timer_t *timer)
{
    (void)timer;
    uint32_t now = lv_tick_get();
    float step = fminf(.08f, (now - tank.last_frame) / 1000.0f);
    tank.last_frame = now;
    if (!tank.available || (tank.pager && lv_tileview_get_tile_active(tank.pager) != tank.page)) {
        return;
    }
    float energy = fminf(1, tank.level / .32f);
    tank.mood = 1 - smooth(.04f, .18f, tank.level);
    tank.phase = fmodf(tank.phase + step * (.10f + .21f * energy), 1);
    tank.kick = pulse(tank.phase, .23f, .42f, .68f) * energy;
    float mobility = smooth(.07f, .28f, tank.level);
    float floor = floor_y + (tank.pager ? 0 : 22 * (1 - mobility));
    float ceiling = fminf(floor - 13, fmaxf(252, tank.line + 40));
    bool was_tapping = tank.tapping;
    float turn_rate = 1.9f;
    float burst_speed = 0;
    if (was_tapping) {
        float age = lv_tick_elaps(tank.tap_started_at) / (float)TAP_DURATION_MS;
        tank.tapping = age < 1;
        tank.tap_recoil = pulse(age, 0, .12f, .35f);
        if (tank.tap_needs_heading) {
            choose_tap_heading(ceiling, floor);
            tank.tap_needs_heading = false;
        }
        turn_rate = age < .1f ? 0 : 12;
        burst_speed = 140 * pulse(age, .25f, .5f, .92f);
        tank.tap_wave = TAP_MAX_WAVE_PX * smooth(0, .25f, tank.level) *
                        sinf(4 * pi * age) * (1 - smooth(0, 1, age));
    }
    move_mascot(ceiling, floor, mobility, step, turn_rate, burst_speed);
    float x = center + (tank.x - center) * mobility;
    float y = floor + (tank.y - floor) * mobility;
    if (was_tapping) {
        y = fminf(floor + 3, y + 4 * tank.tap_recoil);
    }
    lv_obj_set_pos(tank.mascot, pixels(x) - tank.sprite_size / 2, rows(y) - tank.sprite_size / 2);
    lv_obj_invalidate(tank.mascot);

    if (!tank.syncing && tank.water_buffer && (++tank.frames % 3 == 0 || was_tapping)) {
        tank.wave = fmodf(tank.wave + .17f, 2 * pi);
        paint_water(true);
        lv_area_t band;
        lv_obj_get_coords(tank.water, &band);
        int32_t tap_margin = tank.pager ? 0 : TAP_MAX_WAVE_PX;
        band.y2 = band.y1 + LV_MIN(tank.height - 1, rows(tank.line + 7) + tap_margin);
        band.y1 += LV_MAX(0, rows(tank.line - 7) - tap_margin);
        if (!tank.rectangular) {
            float edge = fmaxf(0, fabsf(tank.line - center) - 7);
            float half = sqrtf(center * center - edge * edge);
            band.x2 = band.x1 + pixels(center + half);
            band.x1 += pixels(center - half);
        }
        lv_obj_invalidate_area(tank.water, &band);
    }
}

static lv_obj_t *drawing(lv_obj_t *page, int32_t size, lv_event_cb_t render)
{
    lv_obj_t *object = lv_obj_create(page);
    lv_obj_remove_style_all(object);
    lv_obj_remove_flag(object, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(object, size, size);
    lv_obj_add_event_cb(object, render, LV_EVENT_DRAW_MAIN, NULL);
    return object;
}

void quota_aquarium_create(lv_obj_t *page, lv_obj_t *pager, const quota_aquarium_palette_t *palette, bool rectangular)
{
    tank.palette = palette;
    tank.diameter = lv_display_get_horizontal_resolution(lv_obj_get_display(page));
    tank.height = lv_display_get_vertical_resolution(lv_obj_get_display(page));
    tank.rectangular = rectangular;
    tank.page = page;
    tank.pager = pager;
    tank.x = center;
    tank.y = 292;
    tank.facing = -.2f;
    tank.line = 392;
    tank.sprite_size = pixels(82);
    tank.water = lv_canvas_create(page);
    lv_obj_remove_flag(tank.water, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    tank.water_buffer = lv_draw_buf_create(tank.diameter, tank.height, LV_COLOR_FORMAT_RGB565, LV_STRIDE_AUTO);
    if (tank.water_buffer) {
        paint_water(false);
        lv_canvas_set_draw_buf(tank.water, tank.water_buffer);
    }
    lv_obj_move_background(tank.water);
    tank.mascot = drawing(page, tank.sprite_size, draw_mascot);
    lv_obj_set_pos(tank.mascot, pixels(tank.x) - tank.sprite_size / 2, rows(tank.y) - tank.sprite_size / 2);
    tank.last_frame = lv_tick_get();
    lv_timer_create(animate, 50, NULL);
}

void quota_aquarium_set(bool available, unsigned percent)
{
    float level = LV_MIN(percent, 100) / 100.0f;
    if (tank.available != available || tank.level != level) {
        tank.available = available;
        tank.level = level;
        tank.line = waterline(level);
        if (available) {
            paint_water(false);
        }
        lv_obj_invalidate(tank.water);
    }
    if (available) {
        lv_obj_remove_flag(tank.water, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(tank.mascot, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(tank.water, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(tank.mascot, LV_OBJ_FLAG_HIDDEN);
    }
}

void quota_aquarium_set_syncing(bool syncing)
{
    tank.syncing = syncing;
}

void quota_aquarium_trigger_tap(void)
{
    if (tank.available) {
        tank.tap_started_at = lv_tick_get();
        tank.tap_needs_heading = true;
        tank.tapping = true;
    }
}
