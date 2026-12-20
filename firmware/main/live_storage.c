#include "live_storage.h"

#include <string.h>

#include "esp_efuse.h"
#include "esp_partition.h"
#include "mbedtls/platform_util.h"
#include "nvs_flash.h"
#include "nvs_sec_provider.h"

#if CONFIG_EFUSE_VIRTUAL
#error "Persistent configuration requires physical eFuse key protection"
#endif

static const char partition_name[] = "live_cfg";
static const char namespace_name[] = "zenmux";
static const char record_name[] = "profile_v1";
static bool opened;
static nvs_sec_scheme_t *scheme;

typedef struct {
    uint8_t ssid[sizeof(((wifi_sta_config_t *)0)->ssid)];
    uint8_t password[sizeof(((wifi_sta_config_t *)0)->password)];
    char key[LIVE_KEY_SIZE + 1];
} stored_profile_t;

esp_err_t live_storage_open(bool initialize_key)
{
    if (opened) return ESP_OK;
    if (!esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_NVS, partition_name)) {
        return ESP_ERR_NOT_FOUND;
    }

    const esp_efuse_block_t block = EFUSE_BLK_KEY0 + ZENGADGET_HMAC_KEY_ID;
    bool has_key = esp_efuse_get_key_purpose(block) == ESP_EFUSE_KEY_PURPOSE_HMAC_UP;
    if (!has_key && !initialize_key) return ESP_ERR_NVS_SEC_HMAC_KEY_NOT_FOUND;
    if (has_key && (!esp_efuse_get_key_dis_read(block) || !esp_efuse_get_key_dis_write(block))) {
        return ESP_ERR_INVALID_STATE;
    }
    if (!has_key && !esp_efuse_key_block_unused(block)) return ESP_ERR_NVS_SEC_HMAC_KEY_BLK_ALREADY_USED;

    if (!scheme) {
        const nvs_sec_config_hmac_t config = {.hmac_key_id = ZENGADGET_HMAC_KEY_ID};
        esp_err_t result = nvs_sec_provider_register_hmac(&config, &scheme);
        if (result != ESP_OK) return result;
    }
    nvs_sec_cfg_t keys = {0};
    esp_err_t result = has_key ? nvs_flash_read_security_cfg_v2(scheme, &keys)
                               : nvs_flash_generate_keys_v2(scheme, &keys);
    if (result == ESP_OK) result = nvs_flash_secure_init_partition(partition_name, &keys);
    mbedtls_platform_zeroize(&keys, sizeof(keys));
    opened = result == ESP_OK;
    return result;
}

esp_err_t live_storage_load(wifi_config_t *wifi, char key[LIVE_KEY_SIZE + 1])
{
    if (!opened) return ESP_ERR_INVALID_STATE;
    nvs_handle_t handle;
    esp_err_t result = nvs_open_from_partition(partition_name, namespace_name, NVS_READONLY, &handle);
    if (result != ESP_OK) return result;

    stored_profile_t profile = {0};
    size_t length = sizeof(profile);
    result = nvs_get_blob(handle, record_name, &profile, &length);
    nvs_close(handle);
    if (result == ESP_OK) {
        size_t key_size = strnlen(profile.key, sizeof(profile.key));
        size_t password_size = strnlen((const char *)profile.password, sizeof(profile.password));
        if (length != sizeof(profile) || !profile.ssid[0] || password_size < 8 ||
            password_size >= sizeof(profile.password) || !key_size || key_size > LIVE_KEY_SIZE) {
            result = ESP_ERR_INVALID_RESPONSE;
        }
        for (size_t index = 0; result == ESP_OK && index < key_size; ++index) {
            if (profile.key[index] < 0x21 || profile.key[index] > 0x7e) result = ESP_ERR_INVALID_RESPONSE;
        }
        if (result == ESP_OK) {
            memcpy(wifi->sta.ssid, profile.ssid, sizeof(profile.ssid));
            memcpy(wifi->sta.password, profile.password, sizeof(profile.password));
            memcpy(key, profile.key, sizeof(profile.key));
        }
    }
    mbedtls_platform_zeroize(&profile, sizeof(profile));
    return result;
}

esp_err_t live_storage_save(const wifi_config_t *wifi, const char key[LIVE_KEY_SIZE + 1])
{
    if (!opened) return ESP_ERR_INVALID_STATE;
    nvs_handle_t handle;
    esp_err_t result = nvs_open_from_partition(partition_name, namespace_name, NVS_READWRITE, &handle);
    if (result != ESP_OK) return result;

    stored_profile_t profile;
    memcpy(profile.ssid, wifi->sta.ssid, sizeof(profile.ssid));
    memcpy(profile.password, wifi->sta.password, sizeof(profile.password));
    memcpy(profile.key, key, sizeof(profile.key));
    result = nvs_set_blob(handle, record_name, &profile, sizeof(profile));
    mbedtls_platform_zeroize(&profile, sizeof(profile));
    if (result == ESP_OK) result = nvs_commit(handle);
    nvs_close(handle);
    return result;
}

esp_err_t live_storage_forget(void)
{
    opened = false;
    return nvs_flash_erase_partition(partition_name);
}
