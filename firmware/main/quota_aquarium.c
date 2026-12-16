#include "quota_aquarium.h"

#include <math.h>

enum { tank_size = 400, center = 200, swim_radius = 155, floor_y = center + swim_radius };
static const float pi = 3.14159265f;

static struct {
    lv_obj_t *water;
    lv_obj_t *mascot;
    lv_obj_t *page;
    lv_obj_t *pager;
    int32_t diameter;
    bool available;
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

static float cap_area(float line)
{
    float offset = (line - center) / center;
    return acosf(offset) - offset * sqrtf(1 - offset * offset);
}

static float waterline(float level)
{
    float top = 102;
    float bottom = 392;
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

static void draw_water(lv_event_t *event)
{
    lv_area_t coords;
    lv_obj_get_coords(tank.water, &coords);
    lv_layer_t *layer = lv_event_get_layer(event);
    float amplitude = .7f + 3.2f * sqrtf(tank.level);
    int32_t base = (int32_t)ceilf(tank.line + amplitude);
    for (int32_t row = base; row < tank_size; row += 4) {
        int32_t end = LV_MIN(row + 4, tank_size);
        float offset = fmaxf(fabsf((float)row - center), fabsf((float)end - center));
        float half = sqrtf(center * center - offset * offset);
        lv_color_t shade = lv_color_mix(lv_color_hex(0x176575), lv_color_hex(0x10343F),
                                       (uint8_t)(255 * (tank_size - row) / (tank_size - base)));
        fill(layer, (lv_area_t){coords.x1 + pixels(center - half), coords.y1 + pixels(row),
                                coords.x1 + pixels(center + half) - 1, coords.y1 + pixels(end) - 1}, shade, 0);
    }
    int32_t surface_y = coords.y1 + pixels(base);
    if (surface_y - pixels(12) > layer->_clip_area.y2 || surface_y < layer->_clip_area.y1) {
        return;
    }
    for (int32_t column = 0; column < tank_size; column += 5) {
        float edge = fmaxf(fabsf((float)column - center), fabsf((float)column + 5 - center));
        float half = sqrtf(center * center - edge * edge);
        float wave = tank.line + amplitude * sinf(column * .029f + tank.wave);
        if (wave < center - half || wave >= center + half) {
            continue;
        }
        int32_t left = coords.x1 + pixels(column);
        int32_t right = coords.x1 + pixels(column + 5) - 1;
        int32_t top = coords.y1 + pixels(wave);
        int32_t bottom = coords.y1 + pixels(fminf(base, center + half)) - 1;
        fill(layer, (lv_area_t){left, top, right, bottom}, lv_color_hex(0x176575), 0);
        fill(layer, (lv_area_t){left, top, right, top}, lv_color_hex(0x79C8D4), 0);
    }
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
                   1 - .22f * tank.mood - .07f * tank.kick, 1 - .29f * tank.mood + .07f * tank.kick};
    lv_color_t body = lv_color_white();
    for (int arm = 0; arm < 5; ++arm) {
        int side = arm - 2;
        float phase = fmodf(tank.phase + 1 - arm * .018f, 1);
        float spread = pulse(phase, .04f, .23f, .44f) * (1 - .88f * tank.mood);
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
    lv_color_t eyes = lv_color_hex(tank.mood > .5f ? 0x142531 : 0x103E49);
    for (int side = -1; side <= 1; side += 2) {
        if (tank.mood > .5f) {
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
    float offset = depth - center;
    return sqrtf(fmaxf(0, swim_radius * swim_radius - offset * offset));
}

static float random_fraction(void)
{
    return lv_rand(0, 10000) / 10000.0f;
}

static void move_mascot(float ceiling, float mobility, float step)
{
    tank.y = clamp(tank.y, ceiling, floor_y);
    float width = swim_width(tank.y);
    tank.x = clamp(tank.x, center - width, center + width);
    if (mobility > 0 && !tank.has_heading) {
        tank.heading = 2 * pi * random_fraction();
        tank.has_heading = true;
    }
    float target = mobility > 0 ? tank.heading : -pi / 2 - .2f;
    float delta = atan2f(sinf(target - tank.facing), cosf(target - tank.facing));
    tank.facing += clamp(delta, -1.9f * step, 1.9f * step);
    if (mobility == 0 || fabsf(delta) > .08f) {
        return;
    }

    float distance = step * mobility * (14 + 11 * tank.kick);
    float direction_x = cosf(tank.heading);
    float direction_y = sinf(tank.heading);
    float offset_x = tank.x - center;
    float offset_y = tank.y - center;
    float projection = offset_x * direction_x + offset_y * direction_y;
    float wall = -projection + sqrtf(fmaxf(0, projection * projection + swim_radius * swim_radius -
                                          offset_x * offset_x - offset_y * offset_y));
    float surface = direction_y < 0 ? (ceiling - tank.y) / direction_y : INFINITY;
    float edge = fmaxf(0, fminf(wall, surface));
    float travel = fminf(distance, edge);
    tank.x += travel * direction_x;
    tank.y += travel * direction_y;
    if (distance > edge) {
        float depth = ceiling + (floor_y - ceiling) * (.23f + .54f * random_fraction());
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
    if (!tank.available || lv_tileview_get_tile_active(tank.pager) != tank.page) {
        return;
    }
    float energy = fminf(1, tank.level / .32f);
    tank.mood = 1 - smooth(.04f, .18f, tank.level);
    tank.phase = fmodf(tank.phase + step * (.10f + .21f * energy), 1);
    tank.kick = pulse(tank.phase, .23f, .42f, .68f) * energy;
    float ceiling = fminf(floor_y - 13, fmaxf(252, tank.line + 40));
    float mobility = smooth(.07f, .28f, tank.level);
    move_mascot(ceiling, mobility, step);
    float x = center + (tank.x - center) * mobility;
    float y = floor_y + (tank.y - floor_y) * mobility;
    lv_obj_set_pos(tank.mascot, pixels(x) - tank.sprite_size / 2, pixels(y) - tank.sprite_size / 2);
    lv_obj_invalidate(tank.mascot);

    if (++tank.frames % 3 == 0) {
        tank.wave = fmodf(tank.wave + .17f, 2 * pi);
        lv_area_t band;
        lv_obj_get_coords(tank.water, &band);
        band.y2 = band.y1 + pixels(tank.line + 5);
        band.y1 += pixels(tank.line - 5);
        float edge = fmaxf(0, fabsf(tank.line - center) - 5);
        float half = sqrtf(center * center - edge * edge);
        band.x2 = band.x1 + pixels(center + half);
        band.x1 += pixels(center - half);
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

void quota_aquarium_create(lv_obj_t *page, lv_obj_t *pager)
{
    tank.diameter = lv_display_get_horizontal_resolution(lv_obj_get_display(page));
    tank.page = page;
    tank.pager = pager;
    tank.x = center;
    tank.y = 292;
    tank.facing = -.2f;
    tank.line = 392;
    tank.sprite_size = pixels(82);
    tank.water = drawing(page, tank.diameter, draw_water);
    lv_obj_move_background(tank.water);
    tank.mascot = drawing(page, tank.sprite_size, draw_mascot);
    lv_obj_set_pos(tank.mascot, pixels(tank.x) - tank.sprite_size / 2, pixels(tank.y) - tank.sprite_size / 2);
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
