#include "mock_data.h"

const mock_snapshot_t mock_scenarios[MOCK_SCENARIO_COUNT] = {
    {
        .name = "NORMAL", .data = {
            .has_five_hour = true, .has_seven_day = true, .window = WINDOW_ACTIVE,
            .five_hour_percent = 68, .seven_day_percent = 62, .reset_seconds = 8562,
            .has_balance = true, .has_cost = true, .balance_cents = 2842, .today_cents = 136,
            .request_buckets = MOCK_REQUEST_BUCKETS, .requests = {18, 14, 12, 16, 30, 52, 41, 68, 110, 76, 42, 25},
        },
    },
    {
        .name = "LOW 7D", .data = {
            .has_five_hour = true, .has_seven_day = true, .window = WINDOW_ACTIVE,
            .five_hour_percent = 45, .seven_day_percent = 8, .reset_seconds = 1570,
            .has_balance = true, .has_cost = true, .balance_cents = 620, .today_cents = 482,
            .request_buckets = MOCK_REQUEST_BUCKETS, .requests = {19, 23, 29, 46, 42, 61, 121, 170, 92, 61, 40, 22},
        },
    },
    {
        .name = "IDLE", .data = {
            .has_five_hour = true, .has_seven_day = true, .window = WINDOW_NOT_STARTED,
            .five_hour_percent = 100, .seven_day_percent = 92,
            .has_balance = true, .has_cost = true, .balance_cents = 3300,
            .request_buckets = MOCK_REQUEST_BUCKETS,
        },
    },
    {
        .name = "STALE", .stale = true, .data = {
            .has_five_hour = true, .has_seven_day = true, .window = WINDOW_ACTIVE,
            .five_hour_percent = 52, .seven_day_percent = 33,
            .has_balance = true, .has_cost = true, .balance_cents = 1924, .today_cents = 96,
            .request_buckets = MOCK_REQUEST_BUCKETS, .requests = {0, 5, 12, 13, 39, 42, 32, 66, 51, 32, 21, 11},
        },
    },
    {
        .name = "NEAR EMPTY", .data = {
            .has_five_hour = true, .has_seven_day = true, .window = WINDOW_ACTIVE,
            .five_hour_percent = 4, .seven_day_percent = 24, .reset_seconds = 830,
        },
    },
    {.name = "NO DATA"},
};
