#pragma once

#include "lvgl.h"

typedef struct {
    uint32_t sky;
    uint32_t shallow;
    uint32_t deep;
    uint32_t rim;
    uint32_t body;
    uint32_t eyes;
    uint32_t sad_eyes;
} quota_aquarium_palette_t;

void quota_aquarium_create(lv_obj_t *page, lv_obj_t *pager, const quota_aquarium_palette_t *palette, bool rectangular);
void quota_aquarium_set(bool available, unsigned percent);
void quota_aquarium_set_syncing(bool syncing);
void quota_aquarium_trigger_tap(void);
