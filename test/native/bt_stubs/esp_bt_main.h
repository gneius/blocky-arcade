#pragma once
#include "esp_bt.h"
enum esp_bluedroid_status_t { ESP_BLUEDROID_STATUS_UNINITIALIZED, ESP_BLUEDROID_STATUS_INITIALIZED, ESP_BLUEDROID_STATUS_ENABLED };
inline esp_bluedroid_status_t fakeBluedroidStatus = ESP_BLUEDROID_STATUS_UNINITIALIZED;
inline esp_bluedroid_status_t esp_bluedroid_get_status() { return fakeBluedroidStatus; }
inline esp_err_t esp_bluedroid_init() { fakeBluedroidStatus = ESP_BLUEDROID_STATUS_INITIALIZED; return ESP_OK; }
inline esp_err_t esp_bluedroid_enable() { fakeBluedroidStatus = ESP_BLUEDROID_STATUS_ENABLED; return ESP_OK; }
inline esp_err_t esp_bluedroid_disable() { fakeBluedroidStatus = ESP_BLUEDROID_STATUS_INITIALIZED; return ESP_OK; }
inline esp_err_t esp_bluedroid_deinit() { fakeBluedroidStatus = ESP_BLUEDROID_STATUS_UNINITIALIZED; return ESP_OK; }
