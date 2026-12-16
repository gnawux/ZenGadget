#define _XOPEN_SOURCE 700

#include "zenmux_snapshot.h"

#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

enum { MAX_HOURLY_COUNT = 10000000 };

static bool number(const cJSON *value, double *result)
{
    if (cJSON_IsNumber(value)) {
        *result = value->valuedouble;
    } else if (cJSON_IsString(value)) {
        char *end;
        *result = strtod(value->valuestring, &end);
        if (end == value->valuestring || *end) return false;
    } else {
        return false;
    }
    return isfinite(*result);
}

static bool quota(const cJSON *window, unsigned *percent)
{
    double remaining, cap;
    if (!number(cJSON_GetObjectItemCaseSensitive(window, "remaining_flows"), &remaining) ||
        !number(cJSON_GetObjectItemCaseSensitive(window, "max_flows"), &cap) || cap <= 0) return false;
    *percent = remaining <= 0 ? 0 : remaining >= cap ? 100 : (unsigned)(100 * (remaining / cap));
    return true;
}

static void read_reset(const cJSON *window, time_t now, dashboard_snapshot_t *snapshot)
{
    const cJSON *reset = cJSON_GetObjectItemCaseSensitive(window, "resets_at");
    if (cJSON_IsNull(reset)) {
        snapshot->window = WINDOW_NOT_STARTED;
    } else if (cJSON_IsString(reset)) {
        struct tm utc = {0};
        const char *tail = strptime(reset->valuestring, "%Y-%m-%dT%H:%M:%S", &utc);
        if (tail && *tail == '.' && isdigit((unsigned char)tail[1])) {
            do { ++tail; } while (isdigit((unsigned char)*tail));
        }
        if (!tail || strcmp(tail, "Z")) return;
        double seconds = difftime(mktime(&utc), now);
        if (seconds <= 5 * 3600 + 60) {
            snapshot->window = WINDOW_ACTIVE;
            snapshot->reset_seconds = seconds > 0 ? (unsigned)seconds : 0;
        }
    }
}

bool zenmux_parse_quota(const cJSON *data, time_t now, dashboard_snapshot_t *snapshot)
{
    const cJSON *five_hour = cJSON_GetObjectItemCaseSensitive(data, "quota_5_hour");
    snapshot->has_five_hour = quota(five_hour, &snapshot->five_hour_percent);
    snapshot->has_seven_day = quota(cJSON_GetObjectItemCaseSensitive(data, "quota_7_day"), &snapshot->seven_day_percent);
    read_reset(five_hour, now, snapshot);
    return snapshot->has_five_hour && snapshot->has_seven_day && snapshot->window != WINDOW_UNKNOWN;
}

static bool read_cents(const cJSON *value, uint32_t *cents)
{
    double dollars;
    if (!number(value, &dollars) || dollars < 0 || dollars > (UINT32_MAX - 0.5) / 100.0) return false;
    *cents = (uint32_t)(100 * dollars + 0.5);
    return true;
}

bool zenmux_parse_balance(const cJSON *data, dashboard_snapshot_t *snapshot)
{
    const cJSON *currency = cJSON_GetObjectItemCaseSensitive(data, "currency");
    snapshot->has_balance = cJSON_IsString(currency) && !strcasecmp(currency->valuestring, "usd") &&
                            read_cents(cJSON_GetObjectItemCaseSensitive(data, "total_credits"), &snapshot->balance_cents);
    return snapshot->has_balance;
}

bool zenmux_parse_cost(const cJSON *data, dashboard_snapshot_t *snapshot)
{
    const cJSON *summary = cJSON_GetObjectItemCaseSensitive(data, "summary");
    const cJSON *total = cJSON_GetObjectItemCaseSensitive(summary, "totalCost");
    snapshot->has_cost = read_cents(total, &snapshot->today_cents);
    return snapshot->has_cost || cJSON_IsNull(total);
}

bool zenmux_billing_dates(time_t now, char dates[ZENMUX_BILLING_DAYS][ZENMUX_DATE_SIZE])
{
    for (unsigned day = 0; day < ZENMUX_BILLING_DAYS; ++day) {
        time_t timestamp = now - (ZENMUX_BILLING_DAYS - 1 - day) * 86400;
        struct tm utc;
        if (!gmtime_r(&timestamp, &utc) || strftime(dates[day], ZENMUX_DATE_SIZE, "%Y%m%d", &utc) != 8) return false;
    }
    return true;
}

bool zenmux_parse_usage(const cJSON *data, const char *date, int32_t *hourly)
{
    const cJSON *rows = cJSON_GetObjectItemCaseSensitive(data, "tokensByModel");
    if (!cJSON_IsArray(rows)) return false;
    bool invalid[HOURLY_REQUEST_BUCKETS] = {0};
    bool complete = true;
    const cJSON *row;
    cJSON_ArrayForEach(row, rows) {
        const cJSON *stamp = cJSON_GetObjectItemCaseSensitive(row, "bizTime");
        const char *text = cJSON_IsString(stamp) ? stamp->valuestring : "";
        if (strlen(text) != 10 || strncmp(text, date, 8) ||
            !isdigit((unsigned char)text[8]) || !isdigit((unsigned char)text[9])) {
            complete = false;
            continue;
        }
        unsigned hour = (text[8] - '0') * 10 + text[9] - '0';
        if (hour >= HOURLY_REQUEST_BUCKETS) {
            complete = false;
            continue;
        }
        if (invalid[hour]) continue;
        double count;
        int32_t sum = hourly[hour] == UNKNOWN_REQUEST_COUNT ? 0 : hourly[hour];
        if (!number(cJSON_GetObjectItemCaseSensitive(row, "requestCounts"), &count) ||
            count < 0 || count > MAX_HOURLY_COUNT - sum || count != (int32_t)count) {
            hourly[hour] = UNKNOWN_REQUEST_COUNT;
            invalid[hour] = true;
            complete = false;
        } else {
            hourly[hour] = sum + (int32_t)count;
        }
    }
    return complete;
}

void zenmux_build_trend(const int32_t *hourly, dashboard_snapshot_t *snapshot)
{
    for (int latest = ZENMUX_BILLING_DAYS * HOURLY_REQUEST_BUCKETS - 1; latest >= 0; --latest) {
        if (hourly[latest] == UNKNOWN_REQUEST_COUNT) continue;
        snapshot->request_buckets = HOURLY_REQUEST_BUCKETS;
        for (int bucket = 0; bucket < HOURLY_REQUEST_BUCKETS; ++bucket) {
            int index = latest - (HOURLY_REQUEST_BUCKETS - 1) + bucket;
            snapshot->requests[bucket] = index >= 0 ? hourly[index] : UNKNOWN_REQUEST_COUNT;
        }
        return;
    }
}
