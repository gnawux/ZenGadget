#pragma once

#include "lvgl.h"

void quota_aquarium_create(lv_obj_t *page, lv_obj_t *pager);
void quota_aquarium_set(bool available, unsigned percent);
void quota_aquarium_set_syncing(bool syncing);
