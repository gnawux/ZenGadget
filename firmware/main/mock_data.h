#pragma once

#include "dashboard_data.h"

typedef struct {
    const char *name;
    bool stale;
    dashboard_snapshot_t data;
} mock_snapshot_t;

enum { MOCK_SCENARIO_COUNT = 5 };
extern const mock_snapshot_t mock_scenarios[MOCK_SCENARIO_COUNT];
