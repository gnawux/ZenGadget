#define _XOPEN_SOURCE 700

#include "usb_live.h"

#include <ctype.h>
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

#include "cJSON.h"
#include "dashboard.h"
#include "driver/usb_serial_jtag.h"
#include "esp_crt_bundle.h"
#include "esp_event.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "mbedtls/platform_util.h"

#if !CONFIG_MBEDTLS_HAVE_TIME_DATE || CONFIG_ESP_WIFI_NVS_ENABLED || !CONFIG_ESP_COREDUMP_ENABLE_TO_NONE || CONFIG_LOG_MAXIMUM_LEVEL > 3
#error "USB live requires TLS date validation, Wi-Fi NVS and core dumps disabled, and no debug logging"
#endif

enum {
    KEY_SIZE = 256, SERIAL_LINE_SIZE = 768, RESPONSE_SIZE = 32 * 1024,
    LINK_UP = 1, LINK_FAILED = 2, LINK_ASSOCIATED = 4,
};

typedef struct {
    char bytes[RESPONSE_SIZE];
    size_t length;
    bool overflow;
} response_t;

typedef struct {
    dashboard_live_status_t status;
    dashboard_snapshot_t snapshot;
    bool has_snapshot;
} update_t;

static QueueHandle_t updates;
static TaskHandle_t worker;
static EventGroupHandle_t link_events;
static atomic_uint disconnect_reason;
static bool ui_can_refresh;

static void serial_status(const char *line)
{
    if (usb_serial_jtag_is_connected()) {
        usb_serial_jtag_write_bytes(line, strlen(line), pdMS_TO_TICKS(100));
    }
}

static void publish(dashboard_live_status_t status, const dashboard_snapshot_t *snapshot)
{
    update_t update = {.status = status, .has_snapshot = snapshot != NULL};
    if (snapshot) {
        update.snapshot = *snapshot;
    }
    xQueueOverwrite(updates, &update);
}

static void update_dashboard(lv_timer_t *timer)
{
    (void)timer;
    update_t update;
    if (xQueueReceive(updates, &update, 0) == pdTRUE) {
        ui_can_refresh = update.status != DASHBOARD_LIVE_REFRESHING;
        dashboard_set_live_status(update.status, update.has_snapshot ? &update.snapshot : NULL);
    }
}

static void request_refresh(void)
{
    if (ui_can_refresh && worker) {
        ui_can_refresh = false;
        dashboard_set_live_status(DASHBOARD_LIVE_REFRESHING, NULL);
        xTaskNotifyGive(worker);
    }
}

static int hex_digit(char digit)
{
    if (digit >= '0' && digit <= '9') return digit - '0';
    if (digit >= 'a' && digit <= 'f') return digit - 'a' + 10;
    return -1;
}

static bool decode_hex(const char *input, uint8_t *output, size_t minimum, size_t maximum, bool ascii)
{
    if (!input) return false;
    size_t length = strlen(input);
    if (length % 2 || length / 2 < minimum || length / 2 > maximum) return false;
    for (size_t index = 0; index < length / 2; ++index) {
        int high = hex_digit(input[index * 2]);
        int low = hex_digit(input[index * 2 + 1]);
        if (high < 0 || low < 0) return false;
        uint8_t byte = (uint8_t)(high * 16 + low);
        if (!byte || (ascii && (byte < 0x21 || byte > 0x7e))) return false;
        output[index] = byte;
    }
    return true;
}

static bool parse_setup(char *line, wifi_config_t *config, char *key)
{
    char *state = NULL;
    char *prefix = strtok_r(line, " ", &state);
    char *timestamp = strtok_r(NULL, " ", &state);
    char *ssid = strtok_r(NULL, " ", &state);
    char *password = strtok_r(NULL, " ", &state);
    char *token = strtok_r(NULL, " ", &state);
    if (!prefix || strcmp(prefix, "ZG1") || !timestamp || strtok_r(NULL, " ", &state)) return false;
    char *end;
    long long epoch = strtoll(timestamp, &end, 10);
    if (*end || epoch < 1735689600LL || epoch >= 4102444800LL) return false;
    if (!decode_hex(ssid, config->sta.ssid, 1, sizeof(config->sta.ssid), false) ||
        !decode_hex(password, config->sta.password, 8, 63, false) ||
        !decode_hex(token, (uint8_t *)key, 1, KEY_SIZE, true)) return false;
    struct timeval clock = {.tv_sec = (time_t)epoch};
    return settimeofday(&clock, NULL) == 0;
}

static void wait_for_setup(wifi_config_t *config, char *key)
{
    char line[SERIAL_LINE_SIZE];
    size_t length = 0;
    bool overflow = false;
    for (;;) {
        uint8_t byte;
        if (usb_serial_jtag_read_bytes(&byte, 1, pdMS_TO_TICKS(250)) != 1) continue;
        if (byte != '\n') {
            if (length >= sizeof(line) - 1 || !byte) overflow = true;
            else if (!overflow && byte != '\r') line[length++] = (char)byte;
            continue;
        }
        line[length] = '\0';
        bool accepted = false;
        if (!overflow && strcmp(line, "ZG1?") == 0) {
            serial_status("\nZG1 READY\n");
        } else if (!overflow && parse_setup(line, config, key)) {
            accepted = true;
        } else if (overflow || length) {
            serial_status("\nZG1 BAD_SETUP\n");
        }
        mbedtls_platform_zeroize(line, sizeof(line));
        if (accepted) return;
        mbedtls_platform_zeroize(config, sizeof(*config));
        mbedtls_platform_zeroize(key, KEY_SIZE + 1);
        length = 0;
        overflow = false;
    }
}

static void on_link(void *context, esp_event_base_t base, int32_t event, void *data)
{
    (void)context;
    if (base == IP_EVENT && event == IP_EVENT_STA_GOT_IP) {
        xEventGroupSetBits(link_events, LINK_UP);
    } else if (base == WIFI_EVENT && event == WIFI_EVENT_STA_CONNECTED) {
        xEventGroupSetBits(link_events, LINK_ASSOCIATED);
    } else if (base == WIFI_EVENT && event == WIFI_EVENT_STA_DISCONNECTED) {
        const wifi_event_sta_disconnected_t *disconnected = data;
        atomic_store(&disconnect_reason, disconnected->reason);
        xEventGroupClearBits(link_events, LINK_UP | LINK_ASSOCIATED);
        xEventGroupSetBits(link_events, LINK_FAILED);
    }
}

static bool start_wifi(wifi_config_t *config)
{
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    init.nvs_enable = 0;
    config->sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
    config->sta.threshold.rssi = -127;
    config->sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    return esp_netif_init() == ESP_OK && esp_event_loop_create_default() == ESP_OK &&
           (link_events = xEventGroupCreate()) && esp_netif_create_default_wifi_sta() &&
           esp_wifi_init(&init) == ESP_OK && esp_wifi_set_storage(WIFI_STORAGE_RAM) == ESP_OK &&
           esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_link, NULL) == ESP_OK &&
           esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_CONNECTED, on_link, NULL) == ESP_OK &&
           esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, on_link, NULL) == ESP_OK &&
           esp_wifi_set_mode(WIFI_MODE_STA) == ESP_OK && esp_wifi_set_config(WIFI_IF_STA, config) == ESP_OK &&
           esp_wifi_start() == ESP_OK;
}

static bool connect_wifi(void)
{
    if (xEventGroupGetBits(link_events) & LINK_UP) return true;
    for (unsigned attempt = 0; attempt < 2; ++attempt) {
        xEventGroupClearBits(link_events, LINK_FAILED);
        if (esp_wifi_connect() != ESP_OK) {
            serial_status("\nZG1 WIFI_START_FAILED\n");
            return false;
        }
        const EventBits_t bits = xEventGroupWaitBits(link_events, LINK_UP | LINK_FAILED, pdFALSE,
                                                    pdFALSE, pdMS_TO_TICKS(22000));
        if (bits & LINK_UP) return true;
        if (!(bits & LINK_FAILED)) {
            serial_status(bits & LINK_ASSOCIATED ? "\nZG1 WIFI_NO_IP\n" : "\nZG1 WIFI_TIMEOUT\n");
            esp_wifi_disconnect();
            return false;
        }
        unsigned reason = atomic_load(&disconnect_reason);
        if (reason == WIFI_REASON_NO_AP_FOUND && attempt == 0) {
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }
        char diagnostic[32];
        snprintf(diagnostic, sizeof(diagnostic), "\nZG1 WIFI_REASON %u\n", reason);
        serial_status(diagnostic);
        return false;
    }
    return false;
}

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

static void read_reset(const cJSON *window, dashboard_snapshot_t *snapshot)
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
        double seconds = difftime(mktime(&utc), time(NULL));
        if (seconds <= 5 * 3600 + 60) {
            snapshot->window = WINDOW_ACTIVE;
            snapshot->reset_seconds = seconds > 0 ? (unsigned)seconds : 0;
        }
    }
}

static bool parse_quota(const response_t *response, dashboard_snapshot_t *snapshot)
{
    cJSON *root = cJSON_ParseWithLengthOpts(response->bytes, response->length + 1, NULL, true);
    const cJSON *data = cJSON_GetObjectItemCaseSensitive(root, "data");
    const cJSON *success = cJSON_GetObjectItemCaseSensitive(root, "success");
    if (cJSON_IsObject(data) && !cJSON_IsFalse(success)) {
        const cJSON *five_hour = cJSON_GetObjectItemCaseSensitive(data, "quota_5_hour");
        snapshot->has_five_hour = quota(five_hour, &snapshot->five_hour_percent);
        snapshot->has_seven_day = quota(cJSON_GetObjectItemCaseSensitive(data, "quota_7_day"),
                                        &snapshot->seven_day_percent);
        read_reset(five_hour, snapshot);
    }
    cJSON_Delete(root);
    return snapshot->has_five_hour || snapshot->has_seven_day;
}

static esp_err_t on_http(esp_http_client_event_t *event)
{
    if (event->event_id == HTTP_EVENT_ON_DATA) {
        response_t *response = event->user_data;
        if (response->overflow || (size_t)event->data_len >= sizeof(response->bytes) - response->length) {
            response->overflow = true;
            return ESP_FAIL;
        }
        memcpy(response->bytes + response->length, event->data, event->data_len);
        response->length += event->data_len;
    }
    return ESP_OK;
}

static bool fetch_quota(const char *key, dashboard_snapshot_t *snapshot)
{
    response_t *response = calloc(1, sizeof(*response));
    if (!response) return false;
    const esp_http_client_config_t config = {
        .url = "https://zenmux.dev/api/v1/management/subscription/detail",
        .method = HTTP_METHOD_GET,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .disable_auto_redirect = true,
        .timeout_ms = 8000,
        .event_handler = on_http,
        .user_data = response,
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    bool ok = false;
    if (client) {
        char authorization[sizeof("Bearer ") + KEY_SIZE];
        snprintf(authorization, sizeof(authorization), "Bearer %s", key);
        esp_err_t result = esp_http_client_set_header(client, "Authorization", authorization);
        mbedtls_platform_zeroize(authorization, sizeof(authorization));
        if (result == ESP_OK) result = esp_http_client_perform(client);
        int status = esp_http_client_get_status_code(client);
        if (status >= 300 && status <= 599) {
            char diagnostic[32];
            snprintf(diagnostic, sizeof(diagnostic), "\nZG1 HTTP %d\n", status);
            serial_status(diagnostic);
        } else if (result == ESP_OK && status == 200 && !response->overflow) {
            ok = parse_quota(response, snapshot);
            if (!ok) serial_status("\nZG1 NO_QUOTA\n");
        } else {
            serial_status("\nZG1 TLS_OR_HTTP\n");
        }
        esp_http_client_cleanup(client);
    }
    free(response);
    return ok;
}

static void live_worker(void *context)
{
    (void)context;
    wifi_config_t config = {0};
    char key[KEY_SIZE + 1] = {0};
    usb_serial_jtag_driver_config_t usb = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    usb.rx_buffer_size = 1024;
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&usb));
    esp_log_level_set("HTTP_CLIENT", ESP_LOG_NONE);
    setenv("TZ", "UTC0", 1);
    tzset();
    wait_for_setup(&config, key);
    serial_status("\nZG1 CONNECTING\n");
    publish(DASHBOARD_LIVE_REFRESHING, NULL);
    bool started = start_wifi(&config);
    mbedtls_platform_zeroize(&config, sizeof(config));
    if (!started) {
        mbedtls_platform_zeroize(key, sizeof(key));
        serial_status("\nZG1 WIFI_INIT\n");
        publish(DASHBOARD_LIVE_ERROR, NULL);
        vTaskSuspend(NULL);
    }
    bool has_data = false;
    for (;;) {
        dashboard_snapshot_t snapshot = {0};
        bool connected = connect_wifi();
        if (connected) serial_status("\nZG1 WIFI_OK\n");
        if (connected && fetch_quota(key, &snapshot)) {
            has_data = true;
            serial_status("\nZG1 OK\n");
            publish(snapshot.has_five_hour && snapshot.has_seven_day && snapshot.window != WINDOW_UNKNOWN
                    ? DASHBOARD_LIVE_READY : DASHBOARD_LIVE_PARTIAL, &snapshot);
        } else {
            serial_status("\nZG1 FAILED\n");
            publish(has_data ? DASHBOARD_LIVE_STALE : DASHBOARD_LIVE_ERROR, NULL);
        }
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    }
}

void usb_live_dashboard_create(lv_display_t *display)
{
    updates = xQueueCreate(1, sizeof(update_t));
    ESP_ERROR_CHECK(updates ? ESP_OK : ESP_ERR_NO_MEM);
    dashboard_create_live(display, request_refresh);
    dashboard_set_live_status(DASHBOARD_LIVE_USB_SETUP, NULL);
    lv_timer_create(update_dashboard, 100, NULL);
}

void usb_live_start(void)
{
    ESP_ERROR_CHECK(xTaskCreate(live_worker, "zenmux_live", 8192, NULL, 5, &worker) == pdPASS
                    ? ESP_OK : ESP_ERR_NO_MEM);
}
