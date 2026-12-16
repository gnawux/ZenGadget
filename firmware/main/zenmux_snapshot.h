#pragma once

#include <time.h>

#include "cJSON.h"
#include "dashboard_data.h"

enum { ZENMUX_BILLING_DAYS = 2, ZENMUX_DATE_SIZE = 9 };

bool zenmux_parse_quota(const cJSON *data, time_t now, dashboard_snapshot_t *snapshot);
bool zenmux_parse_balance(const cJSON *data, dashboard_snapshot_t *snapshot);
bool zenmux_parse_cost(const cJSON *data, dashboard_snapshot_t *snapshot);
bool zenmux_billing_dates(time_t now, char dates[ZENMUX_BILLING_DAYS][ZENMUX_DATE_SIZE]);
bool zenmux_parse_usage(const cJSON *data, const char *date, int32_t *hourly);
void zenmux_build_trend(const int32_t *hourly, dashboard_snapshot_t *snapshot);
