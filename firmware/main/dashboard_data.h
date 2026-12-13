#pragma once

#include <stdbool.h>
#include <stdint.h>

enum { MOCK_REQUEST_BUCKETS = 12, HOURLY_REQUEST_BUCKETS = 24, UNKNOWN_REQUEST_COUNT = -1 };

typedef enum {
    WINDOW_UNKNOWN,
    WINDOW_ACTIVE,
    WINDOW_NOT_STARTED,
} window_state_t;

typedef struct {
    bool has_five_hour;
    bool has_seven_day;
    window_state_t window;
    unsigned five_hour_percent;
    unsigned seven_day_percent;
    unsigned reset_seconds;
    bool has_balance;
    bool has_cost;
    uint32_t balance_cents;
    uint32_t today_cents;
    unsigned request_buckets;
    int32_t requests[HOURLY_REQUEST_BUCKETS];
} dashboard_snapshot_t;
