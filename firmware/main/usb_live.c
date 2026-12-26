#define _XOPEN_SOURCE 700

#include "usb_live.h"

#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

#include "dashboard.h"
#ifdef ZENGADGET_PRISM
#include "driver/uart.h"
#include "driver/uart_vfs.h"
#else
#include "driver/usb_serial_jtag.h"
#endif
#include "esp_check.h"
#include "esp_crt_bundle.h"
#include "esp_event.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "esp_wifi_default.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "mbedtls/platform_util.h"
#include "zenmux_snapshot.h"

#ifdef ZENGADGET_REMEMBER_CONFIG
#include "esp_attr.h"
#include "esp_netif_sntp.h"
#include "esp_system.h"
#include "live_storage.h"
#include "nvs_flash.h"
#include "nvs_sec_provider.h"
#endif

#if !CONFIG_MBEDTLS_HAVE_TIME_DATE || CONFIG_ESP_WIFI_NVS_ENABLED || !CONFIG_ESP_COREDUMP_ENABLE_TO_NONE || CONFIG_LOG_MAXIMUM_LEVEL > 3
#error "USB live requires TLS date validation, Wi-Fi NVS and core dumps disabled, and no debug logging"
#endif

enum {
    SERIAL_LINE_SIZE = 768, RESPONSE_SIZE = 256 * 1024, JSON_MAX_DEPTH = 32, REFRESH_MS = 60000,
    LINK_UP = 1, LINK_FAILED = 2, LINK_ASSOCIATED = 4,
};

#ifndef ZENGADGET_REMEMBER_CONFIG
enum { LIVE_KEY_SIZE = 256 };
#endif

typedef struct {
    char bytes[RESPONSE_SIZE];
    size_t length;
    bool overflow;
} response_t;

typedef struct {
    esp_http_client_handle_t client;
    response_t *response;
    bool blocked;
} zenmux_session_t;

static const char api_base[] = "https://zenmux.dev/api/v1/management/";
static const char *const tag = "zenmux_live";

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
#ifdef ZENGADGET_REMEMBER_CONFIG
static atomic_bool can_request_setup;
static atomic_bool setup_requested;
static __NOINIT_ATTR uint32_t next_boot_mode;
static const uint32_t setup_mode = 0x5a475553;
#endif

static esp_err_t setup_serial_init(void)
{
#ifdef ZENGADGET_PRISM
    // The CH343P is wired to the UART0 boot console.
    const uart_config_t config = {
        .baud_rate = 115200, .data_bits = UART_DATA_8_BITS, .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1, .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    esp_err_t result = uart_param_config(UART_NUM_0, &config);
    if (result == ESP_OK) result = uart_driver_install(UART_NUM_0, 1024, 1024, 0, NULL, 0);
    if (result == ESP_OK) uart_vfs_dev_use_driver(UART_NUM_0);
    return result;
#else
    usb_serial_jtag_driver_config_t config = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    config.rx_buffer_size = 1024;
#ifdef ZENGADGET_USB_DIAGNOSTICS
    config.tx_buffer_size = 1024;
#endif
    return usb_serial_jtag_driver_install(&config);
#endif
}

static bool setup_serial_connected(void)
{
#ifdef ZENGADGET_PRISM
    return uart_is_driver_installed(UART_NUM_0);
#else
    return usb_serial_jtag_is_connected();
#endif
}

static bool setup_serial_read_byte(uint8_t *byte)
{
#ifdef ZENGADGET_PRISM
    return uart_read_bytes(UART_NUM_0, byte, 1, pdMS_TO_TICKS(250)) == 1;
#else
    return usb_serial_jtag_read_bytes(byte, 1, pdMS_TO_TICKS(250)) == 1;
#endif
}

static int setup_serial_write(const char *record, size_t length, TickType_t wait)
{
#ifdef ZENGADGET_PRISM
    (void)wait;
    return uart_write_bytes(UART_NUM_0, record, length);
#else
    return usb_serial_jtag_write_bytes(record, length, wait);
#endif
}

static void serial_status(const char *line)
{
    if (setup_serial_connected()) {
        setup_serial_write(line, strlen(line), pdMS_TO_TICKS(100));
    }
}

static bool json_depth_allowed(const char *text, size_t length)
{
    unsigned depth = 0;
    bool quoted = false;
    for (size_t cursor = 0; cursor < length; ++cursor) {
        char value = text[cursor];
        if (quoted) {
            if (value == '\\' && cursor + 1 < length) ++cursor;
            else if (value == '"') quoted = false;
        } else if (value == '"') {
            quoted = true;
        } else if (value == '{' || value == '[') {
            if (++depth > JSON_MAX_DEPTH) return false;
        } else if ((value == '}' || value == ']') && depth) {
            --depth;
        }
    }
    return true;
}

#ifdef ZENGADGET_USB_DIAGNOSTICS
static void write_diagnostic(const char *record, TickType_t wait)
{
    if (!setup_serial_connected()) return;
    size_t length = strlen(record);
    if (setup_serial_write(record, length, wait) != (int)length) {
        ESP_LOGW(tag, "ZGDIAG WRITE_DROPPED");
    }
}

static bool json_space(char value)
{
    return value == ' ' || value == '\t' || value == '\r' || value == '\n';
}

static const char *schema_key(const char *text, size_t length)
{
    static const char *const fields[] = {"success", "data", "quota_5_hour", "quota_7_day",
        "remaining_flows", "max_flows", "resets_at", "currency", "total_credits", "summary",
        "totalCost", "tokensByModel", "bizTime", "requestCounts"};
    for (size_t index = 0; index < sizeof(fields) / sizeof(fields[0]); ++index) {
        if (strlen(fields[index]) == length && memcmp(text, fields[index], length) == 0) return fields[index];
    }
    return "?";
}

static size_t append_shape(char *shape, size_t capacity, const response_t *response, size_t cursor)
{
    size_t used = 0;
    while (cursor < response->length && used + 24 < capacity) {
        char value = response->bytes[cursor++];
        if (json_space(value)) continue;
        if (value && strchr("{}[]:,", value)) {
            shape[used++] = value;
        } else if (value == '"') {
            size_t start = cursor;
            while (cursor < response->length && response->bytes[cursor] != '"') {
                if (response->bytes[cursor++] == '\\' && cursor < response->length) ++cursor;
            }
            size_t length = cursor - start;
            if (cursor < response->length) ++cursor;
            while (cursor < response->length && json_space(response->bytes[cursor])) ++cursor;
            const char *label = cursor < response->length && response->bytes[cursor] == ':'
                                ? schema_key(response->bytes + start, length) : "?";
            shape[used++] = '"';
            size_t label_length = strlen(label);
            memcpy(shape + used, label, label_length);
            used += label_length;
            shape[used++] = '"';
        } else {
            shape[used++] = '?';
            while (cursor < response->length && !json_space(response->bytes[cursor]) &&
                   response->bytes[cursor] && !strchr("{}[]:,\"", response->bytes[cursor])) ++cursor;
        }
    }
    shape[used] = '\0';
    return cursor;
}

static void log_response(const char *endpoint, esp_err_t result, int status, const response_t *response)
{
    char record[256];
    snprintf(record, sizeof(record), "\nZGDIAG RESPONSE %s http=%d err=%d bytes=%zu overflow=%u\n",
             endpoint, status, (int)result, response->length, (unsigned)response->overflow);
    write_diagnostic(record, pdMS_TO_TICKS(100));

    size_t cursor = 0;
    for (unsigned part = 1; part <= 4 && cursor < response->length; ++part) {
        char shape[112];
        cursor = append_shape(shape, sizeof(shape), response, cursor);
        snprintf(record, sizeof(record), "\nZGDIAG SHAPE %s part=%u more=%u tokens=%s\n",
                 endpoint, part, (unsigned)(cursor < response->length), shape);
        write_diagnostic(record, pdMS_TO_TICKS(100));
    }
}

static void log_api_phase(const char *phase, const char *endpoint)
{
    char record[176];
    snprintf(record, sizeof(record), "\nZGDIAG %s %s\n", phase, endpoint);
    write_diagnostic(record, pdMS_TO_TICKS(100));
}

static multi_heap_info_t internal_heap(void)
{
    multi_heap_info_t heap;
    heap_caps_get_info(&heap, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    return heap;
}

static void log_heap(const char *phase, const char *endpoint, const multi_heap_info_t *heap)
{
    char record[208];
    snprintf(record, sizeof(record), "\nZGDIAG HEAP %s %s free=%zu largest=%zu\n",
             phase, endpoint, heap->total_free_bytes, heap->largest_free_block);
    write_diagnostic(record, pdMS_TO_TICKS(100));
}

static void log_sync_baseline(unsigned round)
{
    if (!setup_serial_connected()) return;
    unsigned wifi_up = (xEventGroupGetBits(link_events) & LINK_UP) != 0;
    multi_heap_info_t internal = internal_heap();
    multi_heap_info_t psram;
    heap_caps_get_info(&psram, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    char record[176];
    snprintf(record, sizeof(record), "\nZGDIAG SYNC_BASELINE round=%u wifi_up=%u internal_free=%zu "
             "internal_largest=%zu psram_free=%zu psram_largest=%zu\n",
             round, wifi_up, internal.total_free_bytes, internal.largest_free_block,
             psram.total_free_bytes, psram.largest_free_block);
    write_diagnostic(record, 0);
}

static void log_transport_failure(esp_http_client_handle_t client, const char *endpoint, esp_err_t result)
{
    int socket_errno = esp_http_client_get_errno(client);
    int tls_code = 0;
    int tls_flags = 0;
    esp_err_t tls_error = esp_http_client_get_and_clear_last_tls_error(client, &tls_code, &tls_flags);
    char record[224];
    snprintf(record, sizeof(record), "\nZGDIAG HTTP_TRANSPORT %s err=%d errno=%d tls=%d tls_code=%d tls_flags=%x\n",
             endpoint, (int)result, socket_errno, (int)tls_error, tls_code, (unsigned)tls_flags);
    write_diagnostic(record, pdMS_TO_TICKS(100));
}
#endif

static void publish(dashboard_live_status_t status, const dashboard_snapshot_t *snapshot)
{
    update_t update = {.status = status, .has_snapshot = snapshot != NULL};
    if (snapshot) {
        update.snapshot = *snapshot;
#ifdef ZENGADGET_USB_DIAGNOSTICS
        write_diagnostic("\nZGDIAG SNAPSHOT_PUBLISH\n", 0);
#endif
    }
    xQueueOverwrite(updates, &update);
}

static void update_dashboard(lv_timer_t *timer)
{
    (void)timer;
    update_t update;
    if (xQueueReceive(updates, &update, 0) == pdTRUE) {
        ui_can_refresh = update.status != DASHBOARD_LIVE_REFRESHING &&
                         update.status != DASHBOARD_LIVE_SETUP_FAILED;
#ifdef ZENGADGET_USB_DIAGNOSTICS
        if (update.has_snapshot) write_diagnostic("\nZGDIAG UI_APPLY_BEGIN\n", 0);
#endif
        dashboard_set_live_status(update.status, update.has_snapshot ? &update.snapshot : NULL);
#ifdef ZENGADGET_USB_DIAGNOSTICS
        if (update.has_snapshot) write_diagnostic("\nZGDIAG UI_APPLY_DONE\n", 0);
#endif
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

#ifdef ZENGADGET_REMEMBER_CONFIG
static void request_setup(void)
{
    if (worker && atomic_load(&can_request_setup)) {
        atomic_store(&setup_requested, true);
        xTaskNotifyGive(worker);
    }
}

static void restart_for_setup(void)
{
    if (atomic_load(&setup_requested)) {
        next_boot_mode = setup_mode;
        esp_restart();
    }
}

static void report_storage_result(esp_err_t result, const char *success)
{
    if (result == ESP_OK) {
        serial_status(success);
    } else {
        ESP_LOGW(tag, "Configuration storage: %s", esp_err_to_name(result));
        serial_status("\nZG1 STORAGE_ERROR\n");
    }
}

static bool clock_ready(void)
{
    static bool sntp_started;
    if (time(NULL) >= 1735689600LL && time(NULL) < 4102444800LL) return true;
    if (!sntp_started) {
        const esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
        if (esp_netif_sntp_init(&config) != ESP_OK) return false;
        sntp_started = true;
    }
    esp_netif_sntp_sync_wait(pdMS_TO_TICKS(8000));
    time_t now = time(NULL);
    return now >= 1735689600LL && now < 4102444800LL;
}
#endif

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

static bool parse_setup(char *line, const char *expected_prefix, wifi_config_t *config, char *key)
{
    char *state = NULL;
    char *prefix = strtok_r(line, " ", &state);
    char *timestamp = strtok_r(NULL, " ", &state);
    char *ssid = strtok_r(NULL, " ", &state);
    char *password = strtok_r(NULL, " ", &state);
    char *token = strtok_r(NULL, " ", &state);
    if (!prefix || strcmp(prefix, expected_prefix) || !timestamp || strtok_r(NULL, " ", &state)) return false;
    char *end;
    long long epoch = strtoll(timestamp, &end, 10);
    if (*end || epoch < 1735689600LL || epoch >= 4102444800LL) return false;
    if (!decode_hex(ssid, config->sta.ssid, 1, sizeof(config->sta.ssid), false) ||
        !decode_hex(password, config->sta.password, 8, 63, false) ||
        !decode_hex(token, (uint8_t *)key, 1, LIVE_KEY_SIZE, true)) return false;
    struct timeval clock = {.tv_sec = (time_t)epoch};
    return settimeofday(&clock, NULL) == 0;
}

static bool wait_for_setup(wifi_config_t *config, char *key)
{
    char line[SERIAL_LINE_SIZE];
    size_t length = 0;
    bool overflow = false;
    for (;;) {
        uint8_t byte;
        if (!setup_serial_read_byte(&byte)) continue;
        if (byte != '\n') {
            if (length >= sizeof(line) - 1 || !byte) overflow = true;
            else if (!overflow && byte != '\r') line[length++] = (char)byte;
            continue;
        }
        line[length] = '\0';
        bool accepted = false;
        bool remember = false;
        if (!overflow && strcmp(line, "ZG1?") == 0) {
            serial_status("\nZG1 READY\n");
#ifdef ZENGADGET_REMEMBER_CONFIG
        } else if (!overflow && strcmp(line, "ZG1 INIT_STORAGE") == 0) {
            report_storage_result(live_storage_open(true), "\nZG1 STORAGE_READY\n");
        } else if (!overflow && strcmp(line, "ZG1 FORGET") == 0) {
            report_storage_result(live_storage_forget(), "\nZG1 FORGOT\n");
        } else if (!overflow && strcmp(line, "ZG1R?") == 0) {
            report_storage_result(live_storage_open(false), "\nZG1 REMEMBER_READY\n");
        } else if (!overflow && strncmp(line, "ZG1R ", sizeof("ZG1R ") - 1) == 0) {
            esp_err_t result = live_storage_open(false);
            if (result != ESP_OK) report_storage_result(result, NULL);
            else if ((accepted = parse_setup(line, "ZG1R", config, key))) remember = true;
            else serial_status("\nZG1 BAD_SETUP\n");
#endif
        } else if (!overflow && parse_setup(line, "ZG1", config, key)) {
            accepted = true;
        } else if (overflow || length) {
            serial_status("\nZG1 BAD_SETUP\n");
        }
        mbedtls_platform_zeroize(line, sizeof(line));
        if (accepted) return remember;
        mbedtls_platform_zeroize(config, sizeof(*config));
        mbedtls_platform_zeroize(key, LIVE_KEY_SIZE + 1);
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

static esp_err_t start_wifi(wifi_config_t *config)
{
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    init.nvs_enable = 0;
    config->sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
    config->sta.threshold.rssi = -127;
    config->sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    ESP_RETURN_ON_ERROR(esp_netif_init(), tag, "Initialize network interfaces");
    ESP_RETURN_ON_ERROR(esp_event_loop_create_default(), tag, "Create event loop");
    link_events = xEventGroupCreate();
    ESP_RETURN_ON_FALSE(link_events, ESP_ERR_NO_MEM, tag, "Create link event group");

    const esp_netif_config_t netif_config = ESP_NETIF_DEFAULT_WIFI_STA();
    esp_netif_t *netif = esp_netif_new(&netif_config);
    ESP_RETURN_ON_FALSE(netif, ESP_FAIL, tag, "Create station interface");
    ESP_RETURN_ON_ERROR(esp_netif_attach_wifi_station(netif), tag, "Attach station interface");
    ESP_RETURN_ON_ERROR(esp_wifi_set_default_wifi_sta_handlers(), tag, "Register default station handlers");

    ESP_RETURN_ON_ERROR(esp_wifi_init(&init), tag, "Initialize Wi-Fi");
    ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM), tag, "Select RAM-only Wi-Fi storage");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_link, NULL), tag, "Register IP handler");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_CONNECTED, on_link, NULL), tag, "Register association handler");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, on_link, NULL), tag, "Register disconnect handler");
    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), tag, "Select station mode");
    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_STA, config), tag, "Configure station");
    return esp_wifi_start();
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

static cJSON *get_data(zenmux_session_t *session, const char *endpoint)
{
    if (session->blocked) return NULL;
    char url[192];
    int length = snprintf(url, sizeof(url), "%s%s", api_base, endpoint);
    if (length < 0 || (size_t)length >= sizeof(url) || esp_http_client_set_url(session->client, url) != ESP_OK) {
#ifdef ZENGADGET_USB_DIAGNOSTICS
        log_api_phase("HTTP_REQUEST_SETUP", endpoint);
#endif
        return NULL;
    }

    response_t *response = session->response;
    response->length = 0;
    response->overflow = false;
#ifdef ZENGADGET_USB_DIAGNOSTICS
    log_api_phase("REQUEST", endpoint);
#endif
    esp_err_t result = esp_http_client_perform(session->client);
    int status = esp_http_client_get_status_code(session->client);
#ifdef ZENGADGET_USB_DIAGNOSTICS
    multi_heap_info_t after_http = internal_heap();
    log_heap("AFTER_HTTP", endpoint, &after_http);
    log_response(endpoint, result, status, response);
#endif
    if (result != ESP_OK) {
#ifdef ZENGADGET_USB_DIAGNOSTICS
        log_transport_failure(session->client, endpoint, result);
#endif
        esp_http_client_close(session->client);
        serial_status("\nZG1 TLS_OR_HTTP\n");
        return NULL;
    }
#ifdef ZENGADGET_USB_DIAGNOSTICS
    if (status != 200) log_api_phase("HTTP_STATUS", endpoint);
    if (response->overflow) log_api_phase("RESPONSE_LIMIT", endpoint);
#endif
    if (status >= 300 && status <= 599) {
        char diagnostic[32];
        snprintf(diagnostic, sizeof(diagnostic), "\nZG1 HTTP %d\n", status);
        serial_status(diagnostic);
        session->blocked = status == 401 || status == 429;
        return NULL;
    }
    if (status != 200 || response->overflow) {
        if (response->overflow) esp_http_client_close(session->client);
        serial_status(response->overflow ? "\nZG1 RESPONSE_LIMIT\n" : "\nZG1 TLS_OR_HTTP\n");
        return NULL;
    }

    if (!json_depth_allowed(response->bytes, response->length)) {
#ifdef ZENGADGET_USB_DIAGNOSTICS
        log_api_phase("JSON_DEPTH_LIMIT", endpoint);
#endif
        return NULL;
    }
    response->bytes[response->length] = '\0';
    cJSON *root = cJSON_ParseWithLengthOpts(response->bytes, response->length + 1, NULL, true);
    if (!root) {
#ifdef ZENGADGET_USB_DIAGNOSTICS
        log_api_phase("JSON_PARSE_FAILED", endpoint);
#endif
        return NULL;
    }
    cJSON *data = cJSON_GetObjectItemCaseSensitive(root, "data");
    if (cJSON_IsObject(data) && !cJSON_IsFalse(cJSON_GetObjectItemCaseSensitive(root, "success"))) {
        data = cJSON_DetachItemViaPointer(root, data);
    } else {
        data = NULL;
    }
    cJSON_Delete(root);
#ifdef ZENGADGET_USB_DIAGNOSTICS
    log_api_phase(data ? "PARSED" : "JSON_SCHEMA", endpoint);
#endif
    return data;
}

static void release_data(cJSON *data, const char *endpoint)
{
    if (!data) return;
#ifdef ZENGADGET_USB_DIAGNOSTICS
    multi_heap_info_t with_tree = internal_heap();
#else
    (void)endpoint;
#endif
    cJSON_Delete(data);
#ifdef ZENGADGET_USB_DIAGNOSTICS
    multi_heap_info_t after_free = internal_heap();
    log_heap("WITH_TREE", endpoint, &with_tree);
    log_heap("AFTER_FREE", endpoint, &after_free);
#endif
}

static dashboard_live_status_t fetch_snapshot(const char *key, dashboard_snapshot_t *snapshot, bool *quota_valid)
{
    response_t *response = malloc(sizeof(*response));
    if (!response) return DASHBOARD_LIVE_ERROR;
    const esp_http_client_config_t config = {
        .url = api_base,
        .method = HTTP_METHOD_GET,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .disable_auto_redirect = true,
        .max_authorization_retries = -1,
        .timeout_ms = 8000,
        .event_handler = on_http,
        .user_data = response,
    };
    zenmux_session_t session = {.client = esp_http_client_init(&config), .response = response};
#ifndef ZENGADGET_PRISM
    unsigned success = 0;
#endif
    if (session.client) {
        char authorization[sizeof("Bearer ") + LIVE_KEY_SIZE];
        snprintf(authorization, sizeof(authorization), "Bearer %s", key);
        esp_err_t result = esp_http_client_set_header(session.client, "Authorization", authorization);
        mbedtls_platform_zeroize(authorization, sizeof(authorization));
        if (result == ESP_OK) {
            const char *subscription_endpoint = "subscription/detail";
            cJSON *subscription = get_data(&session, subscription_endpoint);
            time_t sampled_at = time(NULL);
            *quota_valid = zenmux_parse_quota(subscription, sampled_at, snapshot);
#ifdef ZENGADGET_PRISM
            *quota_valid = snapshot->has_five_hour && snapshot->window != WINDOW_UNKNOWN;
            if (subscription && !snapshot->has_five_hour) serial_status("\nZG1 NO_QUOTA\n");
            release_data(subscription, subscription_endpoint);
#else
            success += *quota_valid;
            if (subscription && !snapshot->has_five_hour && !snapshot->has_seven_day) serial_status("\nZG1 NO_QUOTA\n");
            release_data(subscription, subscription_endpoint);

            const char *balance_endpoint = "payg/balance";
            cJSON *balance = get_data(&session, balance_endpoint);
            success += zenmux_parse_balance(balance, snapshot);
            release_data(balance, balance_endpoint);

            char dates[ZENMUX_BILLING_DAYS][ZENMUX_DATE_SIZE];
            if (zenmux_billing_dates(sampled_at, dates)) {
                char endpoint[128];
                snprintf(endpoint, sizeof(endpoint), "cost?type=cost&query_dimension=BIZ_DT&query_time=%s&bill_types=metered,fallbackMetered",
                         dates[ZENMUX_BILLING_DAYS - 1]);
                cJSON *cost = get_data(&session, endpoint);
                success += zenmux_parse_cost(cost, snapshot);
                release_data(cost, endpoint);

                int32_t hourly[ZENMUX_BILLING_DAYS * HOURLY_REQUEST_BUCKETS];
                for (size_t index = 0; index < sizeof(hourly) / sizeof(hourly[0]); ++index) {
                    hourly[index] = UNKNOWN_REQUEST_COUNT;
                }
                for (unsigned day = 0; day < ZENMUX_BILLING_DAYS; ++day) {
                    snprintf(endpoint, sizeof(endpoint), "usage?type=usage&query_dimension=BIZ_DT&query_time=%s", dates[day]);
                    cJSON *usage = get_data(&session, endpoint);
                    success += zenmux_parse_usage(usage, dates[day], hourly + day * HOURLY_REQUEST_BUCKETS);
                    release_data(usage, endpoint);
                }
                zenmux_build_trend(hourly, snapshot);
            }
#endif
            double elapsed = difftime(time(NULL), sampled_at);
            if (snapshot->window == WINDOW_ACTIVE && elapsed > 0) {
                snapshot->reset_seconds = elapsed >= snapshot->reset_seconds ? 0 : snapshot->reset_seconds - (unsigned)elapsed;
            }
        }
        esp_http_client_cleanup(session.client);
    }
    free(response);
#ifdef ZENGADGET_PRISM
    if (*quota_valid) return DASHBOARD_LIVE_READY;
    return snapshot->has_five_hour ? DASHBOARD_LIVE_PARTIAL : DASHBOARD_LIVE_ERROR;
#else
    if (success == 3 + ZENMUX_BILLING_DAYS) return DASHBOARD_LIVE_READY;
    if (snapshot->has_five_hour || snapshot->has_seven_day || snapshot->has_balance ||
        snapshot->has_cost || snapshot->request_buckets) return DASHBOARD_LIVE_PARTIAL;
    return DASHBOARD_LIVE_ERROR;
#endif
}

static void live_worker(void *context)
{
    (void)context;
    wifi_config_t config = {0};
    char key[LIVE_KEY_SIZE + 1] = {0};
    esp_err_t result = setup_serial_init();
    if (result != ESP_OK) {
        ESP_LOGE(tag, "USB setup initialization failed: %s", esp_err_to_name(result));
        publish(DASHBOARD_LIVE_SETUP_FAILED, NULL);
        vTaskDelete(NULL);
        return;
    }
    esp_log_level_set("HTTP_CLIENT", ESP_LOG_NONE);
    setenv("TZ", "UTC0", 1);
    tzset();
    bool loaded = false;
#ifdef ZENGADGET_REMEMBER_CONFIG
    bool setup_only = esp_reset_reason() == ESP_RST_SW && next_boot_mode == setup_mode;
    next_boot_mode = 0;
    if (!setup_only) {
        result = live_storage_open(false);
        if (result == ESP_OK) result = live_storage_load(&config, key);
        loaded = result == ESP_OK;
        if (!loaded && result != ESP_ERR_NVS_NOT_FOUND && result != ESP_ERR_NVS_SEC_HMAC_KEY_NOT_FOUND) {
            report_storage_result(result, NULL);
        }
    }
#endif
    bool remember = !loaded && wait_for_setup(&config, key);
#ifdef ZENGADGET_REMEMBER_CONFIG
    atomic_store(&can_request_setup, true);
#endif
    serial_status("\nZG1 CONNECTING\n");
    result = start_wifi(&config);
    if (!remember || result != ESP_OK) mbedtls_platform_zeroize(&config, sizeof(config));
    if (result != ESP_OK) {
        mbedtls_platform_zeroize(key, sizeof(key));
        ESP_LOGE(tag, "Wi-Fi initialization failed: %s", esp_err_to_name(result));
        serial_status("\nZG1 WIFI_INIT\n");
        publish(DASHBOARD_LIVE_SETUP_FAILED, NULL);
#ifdef ZENGADGET_REMEMBER_CONFIG
        for (;;) {
            restart_for_setup();
            ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        }
#else
        vTaskDelete(NULL);
        return;
#endif
    }
    bool has_data = false;
#ifdef ZENGADGET_USB_DIAGNOSTICS
    unsigned round = 0;
#endif
    for (;;) {
#ifdef ZENGADGET_REMEMBER_CONFIG
        restart_for_setup();
#endif
        TickType_t start = xTaskGetTickCount();
#ifdef ZENGADGET_USB_DIAGNOSTICS
        log_sync_baseline(++round);
#endif
        publish(DASHBOARD_LIVE_REFRESHING, NULL);
        dashboard_snapshot_t snapshot = {0};
        bool connected = connect_wifi();
        if (connected) serial_status("\nZG1 WIFI_OK\n");
        bool ready = connected;
#ifdef ZENGADGET_REMEMBER_CONFIG
        if (ready && loaded && !clock_ready()) {
            ready = false;
            serial_status("\nZG1 CLOCK_WAIT\n");
        }
#endif
        bool quota_valid = false;
        dashboard_live_status_t status = ready ? fetch_snapshot(key, &snapshot, &quota_valid) : DASHBOARD_LIVE_ERROR;
#ifdef ZENGADGET_REMEMBER_CONFIG
        if (remember) {
            if (quota_valid) report_storage_result(live_storage_save(&config, key), "\nZG1 SAVED\n");
            else serial_status("\nZG1 NOT_SAVED\n");
            mbedtls_platform_zeroize(&config, sizeof(config));
            remember = false;
        }
#endif
#ifdef ZENGADGET_USB_DIAGNOSTICS
        char diagnostic[64];
        snprintf(diagnostic, sizeof(diagnostic), "\nZGDIAG WORKER_STACK_MIN %u\n", (unsigned)uxTaskGetStackHighWaterMark(NULL));
        write_diagnostic(diagnostic, pdMS_TO_TICKS(100));
#endif
        ulTaskNotifyTake(pdTRUE, 0);
#ifdef ZENGADGET_REMEMBER_CONFIG
        restart_for_setup();
#endif
        if (status != DASHBOARD_LIVE_ERROR) {
            has_data = true;
            serial_status(status == DASHBOARD_LIVE_READY ? "\nZG1 OK\n" : "\nZG1 PARTIAL\n");
            publish(status, &snapshot);
        } else {
            serial_status("\nZG1 FAILED\n");
            publish(has_data ? DASHBOARD_LIVE_STALE : DASHBOARD_LIVE_ERROR, NULL);
        }
        TickType_t elapsed = xTaskGetTickCount() - start;
        TickType_t period = pdMS_TO_TICKS(REFRESH_MS);
        ulTaskNotifyTake(pdTRUE, elapsed < period ? period - elapsed : period);
    }
}

void usb_live_dashboard_create(lv_display_t *display)
{
    updates = xQueueCreate(1, sizeof(update_t));
    ESP_ERROR_CHECK(updates ? ESP_OK : ESP_ERR_NO_MEM);
#ifdef ZENGADGET_REMEMBER_CONFIG
    dashboard_set_setup_action(request_setup);
#endif
    dashboard_create_live(display, request_refresh);
    dashboard_set_live_status(DASHBOARD_LIVE_USB_SETUP, NULL);
    lv_timer_create(update_dashboard, 100, NULL);
}

static void *allocate_json_in_psram(size_t size)
{
    return heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
}

void usb_live_start(void)
{
    cJSON_Hooks hooks = {.malloc_fn = allocate_json_in_psram, .free_fn = heap_caps_free};
    cJSON_InitHooks(&hooks);
    ESP_ERROR_CHECK(xTaskCreate(live_worker, "zenmux_live", 8192, NULL, 5, &worker) == pdPASS
                    ? ESP_OK : ESP_ERR_NO_MEM);
}
