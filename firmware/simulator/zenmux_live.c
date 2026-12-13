#define _DARWIN_C_SOURCE
#define _DEFAULT_SOURCE
#define _XOPEN_SOURCE 700

#include "zenmux_live.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

#include <curl/curl.h>
#include <json-c/json.h>

#define ZENMUX_BASE "https://zenmux.dev/api/v1/management/"
enum { MAX_RESPONSE = 2 * 1024 * 1024, MAX_HOURLY_COUNT = 10000000, BILLING_DAYS = 2 };

typedef struct {
    char *bytes;
    size_t size;
} response_t;

static size_t receive_body(char *bytes, size_t size, size_t count, void *context)
{
    response_t *response = context;
    if (!size || count > (MAX_RESPONSE - response->size) / size) {
        return 0;
    }
    size_t length = size * count;
    char *grown = realloc(response->bytes, response->size + length);
    if (!grown) {
        return 0;
    }
    response->bytes = grown;
    memcpy(grown + response->size, bytes, length);
    response->size += length;
    return length;
}

static json_object *field(json_object *object, const char *name)
{
    json_object *value = NULL;
    json_object_object_get_ex(object, name, &value);
    return value;
}

static bool number(json_object *value, double *result)
{
    if (json_object_is_type(value, json_type_string)) {
        const char *start = json_object_get_string(value);
        char *end = NULL;
        *result = strtod(start, &end);
        if (end == start || *end != '\0') {
            return false;
        }
    } else if (json_object_is_type(value, json_type_double) || json_object_is_type(value, json_type_int)) {
        *result = json_object_get_double(value);
    } else {
        return false;
    }
    return isfinite(*result);
}

static json_object *get_data(CURL *curl, const char *endpoint)
{
    char url[256];
    int length = snprintf(url, sizeof(url), ZENMUX_BASE "%s", endpoint);
    if (length < 0 || (size_t)length >= sizeof(url)) {
        return NULL;
    }
    response_t response = {0};
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    long status = 0;
    json_object *result = NULL;
    if (curl_easy_perform(curl) == CURLE_OK &&
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status) == CURLE_OK && status == 200 && response.size) {
        json_tokener *parser = json_tokener_new();
        if (parser) {
            json_tokener_set_flags(parser, JSON_TOKENER_STRICT);
            json_object *root = json_tokener_parse_ex(parser, response.bytes, (int)response.size);
            json_object *data = field(root, "data");
            json_object *success = field(root, "success");
            if (json_tokener_get_error(parser) == json_tokener_success && json_object_is_type(data, json_type_object) &&
                (!json_object_is_type(success, json_type_boolean) || json_object_get_boolean(success))) {
                result = json_object_get(data);
            }
            json_object_put(root);
            json_tokener_free(parser);
        }
    }
    free(response.bytes);
    return result;
}

static bool quota_remaining(json_object *window, unsigned *percent)
{
    double remaining;
    double cap;
    if (!number(field(window, "remaining_flows"), &remaining) || !number(field(window, "max_flows"), &cap) || cap <= 0) {
        return false;
    }
    double fraction = remaining / cap;
    *percent = fraction <= 0 ? 0 : fraction >= 1 ? 100 : (unsigned)(100 * fraction);
    return true;
}

static void read_reset(json_object *window, dashboard_snapshot_t *snapshot)
{
    json_object *value = NULL;
    if (!json_object_object_get_ex(window, "resets_at", &value)) {
        return;
    }
    if (!value) {
        snapshot->window = WINDOW_NOT_STARTED;
        return;
    }
    if (!json_object_is_type(value, json_type_string)) {
        return;
    }
    struct tm utc = {0};
    const char *stamp = json_object_get_string(value);
    const char *suffix = strptime(stamp, "%Y-%m-%dT%H:%M:%S", &utc);
    if (suffix && *suffix == '.' && isdigit((unsigned char)suffix[1])) {
        ++suffix;
        while (isdigit((unsigned char)*suffix)) {
            ++suffix;
        }
    }
    if (!suffix || strcmp(suffix, "Z") != 0) {
        return;
    }
    double seconds = difftime(timegm(&utc), time(NULL));
    if (seconds <= 5 * 3600 + 60) {
        snapshot->window = WINDOW_ACTIVE;
        snapshot->reset_seconds = seconds > 0 ? (unsigned)seconds : 0;
    }
}

static bool read_cents(json_object *value, uint32_t *cents)
{
    double dollars;
    if (!number(value, &dollars) || dollars < 0 || dollars > (UINT32_MAX - 0.5) / 100.0) {
        return false;
    }
    *cents = (uint32_t)(100 * dollars + 0.5);
    return true;
}

static bool billing_days(char dates[BILLING_DAYS][9])
{
    time_t now = time(NULL);
    struct tm local;
    if (!localtime_r(&now, &local)) {
        return false;
    }
    if (strftime(dates[1], sizeof(dates[1]), "%Y%m%d", &local) != 8) {
        return false;
    }
    local.tm_hour = 12;
    local.tm_isdst = -1;
    --local.tm_mday;
    return mktime(&local) != (time_t)-1 && strftime(dates[0], sizeof(dates[0]), "%Y%m%d", &local) == 8;
}

static bool read_usage(json_object *data, const char *date, int32_t *hourly)
{
    json_object *rows = field(data, "tokensByModel");
    if (!json_object_is_type(rows, json_type_array)) {
        return false;
    }
    bool invalid[24] = {0};
    for (size_t index = 0; index < json_object_array_length(rows); ++index) {
        json_object *row = json_object_array_get_idx(rows, index);
        json_object *stamp = field(row, "bizTime");
        if (!json_object_is_type(stamp, json_type_string) || json_object_get_string_len(stamp) != 10) {
            continue;
        }
        const char *text = json_object_get_string(stamp);
        if (strncmp(text, date, 8) != 0 || !isdigit((unsigned char)text[8]) || !isdigit((unsigned char)text[9])) {
            continue;
        }
        int hour = (text[8] - '0') * 10 + text[9] - '0';
        if (hour >= 24 || invalid[hour]) {
            continue;
        }
        double count;
        int32_t sum = hourly[hour] == UNKNOWN_REQUEST_COUNT ? 0 : hourly[hour];
        if (!number(field(row, "requestCounts"), &count) || count < 0 || count > MAX_HOURLY_COUNT - sum ||
            count != (int32_t)count) {
            hourly[hour] = UNKNOWN_REQUEST_COUNT;
            invalid[hour] = true;
        } else {
            hourly[hour] = sum + (int32_t)count;
        }
    }
    return true;
}

zenmux_fetch_status_t zenmux_fetch(dashboard_snapshot_t *snapshot)
{
    *snapshot = (dashboard_snapshot_t){0};
    const char *key = getenv("ZENMUX_PLATFORM_KEY");
    if (!key || !*key) {
        return ZENMUX_FETCH_FAILED;
    }
    for (const unsigned char *byte = (const unsigned char *)key; *byte; ++byte) {
        if (*byte < 0x21 || *byte > 0x7e) {
            return ZENMUX_FETCH_FAILED;
        }
    }

    CURL *curl = curl_easy_init();
    if (!curl) {
        return ZENMUX_FETCH_FAILED;
    }
    curl_easy_setopt(curl, CURLOPT_HTTPAUTH, (long)CURLAUTH_BEARER);
    curl_easy_setopt(curl, CURLOPT_XOAUTH2_BEARER, key);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 0L);
    curl_easy_setopt(curl, CURLOPT_PROXY, "");
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT_MS, 2500L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, 6000L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, receive_body);

    unsigned success = 0;
    char dates[BILLING_DAYS][9];
    if (billing_days(dates)) {
        char endpoint[128];
        int32_t hourly[BILLING_DAYS * 24];
        for (size_t index = 0; index < sizeof(hourly) / sizeof(hourly[0]); ++index) {
            hourly[index] = UNKNOWN_REQUEST_COUNT;
        }
        for (unsigned day = 0; day < BILLING_DAYS; ++day) {
            snprintf(endpoint, sizeof(endpoint), "usage?type=usage&query_dimension=BIZ_DT&query_time=%s", dates[day]);
            json_object *usage = get_data(curl, endpoint);
            success += read_usage(usage, dates[day], hourly + 24 * day);
            json_object_put(usage);
        }
        for (int latest = BILLING_DAYS * 24 - 1; latest >= 0; --latest) {
            if (hourly[latest] != UNKNOWN_REQUEST_COUNT) {
                snapshot->request_buckets = HOURLY_REQUEST_BUCKETS;
                for (int bucket = 0; bucket < HOURLY_REQUEST_BUCKETS; ++bucket) {
                    int index = latest - (HOURLY_REQUEST_BUCKETS - 1) + bucket;
                    snapshot->requests[bucket] = index >= 0 ? hourly[index] : UNKNOWN_REQUEST_COUNT;
                }
                break;
            }
        }

        snprintf(endpoint, sizeof(endpoint), "cost?type=cost&query_dimension=BIZ_DT&query_time=%s&bill_types=metered,fallbackMetered", dates[1]);
        json_object *cost = get_data(curl, endpoint);
        json_object *summary = field(cost, "summary");
        success += json_object_is_type(summary, json_type_object);
        snapshot->has_cost = read_cents(field(summary, "totalCost"), &snapshot->today_cents);
        json_object_put(cost);
    }

    json_object *balance = get_data(curl, "payg/balance");
    const char *currency = json_object_get_string(field(balance, "currency"));
    if (currency && strcasecmp(currency, "usd") == 0) {
        snapshot->has_balance = read_cents(field(balance, "total_credits"), &snapshot->balance_cents);
    }
    success += snapshot->has_balance;
    json_object_put(balance);

    json_object *subscription = get_data(curl, "subscription/detail");
    json_object *five_hour = field(subscription, "quota_5_hour");
    snapshot->has_five_hour = quota_remaining(five_hour, &snapshot->five_hour_percent);
    snapshot->has_seven_day = quota_remaining(field(subscription, "quota_7_day"), &snapshot->seven_day_percent);
    read_reset(five_hour, snapshot);
    success += snapshot->has_five_hour && snapshot->has_seven_day;
    json_object_put(subscription);
    curl_easy_cleanup(curl);

    return success == BILLING_DAYS + 3 ? ZENMUX_FETCH_OK
           : success || snapshot->has_five_hour || snapshot->has_seven_day ? ZENMUX_FETCH_PARTIAL
           : ZENMUX_FETCH_FAILED;
}
