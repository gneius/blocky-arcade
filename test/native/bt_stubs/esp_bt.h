#pragma once
#include <stdint.h>
#include <string.h>
using esp_err_t = int;
constexpr esp_err_t ESP_OK = 0;
constexpr esp_err_t ESP_FAIL = -1;
using esp_bd_addr_t = uint8_t[6];
using esp_bt_pin_code_t = uint8_t[16];
enum esp_bt_controller_status_t { ESP_BT_CONTROLLER_STATUS_IDLE, ESP_BT_CONTROLLER_STATUS_INITED, ESP_BT_CONTROLLER_STATUS_ENABLED };
struct esp_bt_controller_config_t {};
#define BT_CONTROLLER_INIT_CONFIG_DEFAULT() esp_bt_controller_config_t{}
constexpr int ESP_BT_MODE_BTDM = 0;
inline esp_bt_controller_status_t fakeControllerStatus = ESP_BT_CONTROLLER_STATUS_IDLE;
inline esp_bt_controller_status_t esp_bt_controller_get_status() { return fakeControllerStatus; }
inline esp_err_t esp_bt_controller_init(esp_bt_controller_config_t*) { fakeControllerStatus = ESP_BT_CONTROLLER_STATUS_INITED; return ESP_OK; }
inline esp_err_t esp_bt_controller_enable(int) { fakeControllerStatus = ESP_BT_CONTROLLER_STATUS_ENABLED; return ESP_OK; }
inline esp_err_t esp_bt_controller_disable() { fakeControllerStatus = ESP_BT_CONTROLLER_STATUS_INITED; return ESP_OK; }
inline esp_err_t esp_bt_controller_deinit() { fakeControllerStatus = ESP_BT_CONTROLLER_STATUS_IDLE; return ESP_OK; }
