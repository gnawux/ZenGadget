#pragma once

#include "esp_err.h"
#include "esp_wifi_types.h"

enum { LIVE_KEY_SIZE = 256 };

esp_err_t live_storage_open(bool initialize_key);
esp_err_t live_storage_load(wifi_config_t *wifi, char key[LIVE_KEY_SIZE + 1]);
esp_err_t live_storage_save(const wifi_config_t *wifi, const char key[LIVE_KEY_SIZE + 1]);
esp_err_t live_storage_forget(void);
