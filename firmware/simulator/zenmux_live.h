#pragma once

#include "dashboard_data.h"

typedef enum {
    ZENMUX_FETCH_FAILED,
    ZENMUX_FETCH_PARTIAL,
    ZENMUX_FETCH_OK,
} zenmux_fetch_status_t;

zenmux_fetch_status_t zenmux_fetch(dashboard_snapshot_t *snapshot);
