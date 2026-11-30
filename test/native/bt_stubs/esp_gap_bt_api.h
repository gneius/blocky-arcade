#pragma once
#include "esp_bt.h"
#define BT_SSP_INCLUDED 0
#define TRUE 1
constexpr int ESP_BT_COD_MAJOR_DEV_AV = 4;
inline uint32_t esp_bt_gap_get_cod_major_dev(uint32_t cod) { return (cod >> 8) & 0x1f; }
inline uint32_t esp_bt_gap_get_cod_minor_dev(uint32_t cod) { return (cod >> 2) & 0x3f; }
constexpr int ESP_BT_EIR_TYPE_SHORT_LOCAL_NAME = 0x08;
constexpr int ESP_BT_EIR_TYPE_CMPL_LOCAL_NAME = 0x09;
constexpr int ESP_BT_EIR_TYPE_INCMPL_16BITS_UUID = 0x02;
constexpr int ESP_BT_EIR_TYPE_CMPL_16BITS_UUID = 0x03;
enum esp_bt_gap_cb_event_t { ESP_BT_GAP_DISC_RES_EVT, ESP_BT_GAP_DISC_STATE_CHANGED_EVT, ESP_BT_GAP_PIN_REQ_EVT };
enum esp_bt_gap_dev_prop_type_t { ESP_BT_GAP_DEV_PROP_BDNAME, ESP_BT_GAP_DEV_PROP_COD, ESP_BT_GAP_DEV_PROP_EIR };
struct esp_bt_gap_dev_prop_t { esp_bt_gap_dev_prop_type_t type; int len; void* val; };
constexpr int ESP_BT_GAP_DISCOVERY_STOPPED = 0;
constexpr int ESP_BT_GAP_DISCOVERY_STARTED = 1;
struct esp_bt_gap_cb_param_t {
  struct { esp_bd_addr_t bda; int num_prop; esp_bt_gap_dev_prop_t* prop; } disc_res;
  struct { int state; } disc_st_chg;
  struct { esp_bd_addr_t bda; bool min_16_digit; } pin_req;
};
using esp_bt_gap_cb_t = void (*)(esp_bt_gap_cb_event_t, esp_bt_gap_cb_param_t*);
inline esp_bt_gap_cb_t fakeGapCallback = nullptr;
inline esp_err_t fakeDiscoveryResult = ESP_OK;
inline unsigned fakeDiscoveryStarts = 0;
inline unsigned fakeDiscoveryCancels = 0;
constexpr int ESP_BT_PIN_TYPE_VARIABLE = 0;
constexpr int ESP_BT_CONNECTABLE = 0;
constexpr int ESP_BT_NON_DISCOVERABLE = 0;
constexpr int ESP_BT_INQ_MODE_GENERAL_INQUIRY = 0;
inline esp_err_t esp_bt_gap_register_callback(esp_bt_gap_cb_t cb) { fakeGapCallback = cb; return ESP_OK; }
inline esp_err_t esp_bt_gap_set_pin(int, int, esp_bt_pin_code_t) { return ESP_OK; }
inline esp_err_t esp_bt_gap_set_scan_mode(int, int) { return ESP_OK; }
inline esp_err_t esp_bt_gap_pin_reply(uint8_t*, bool, uint8_t, uint8_t*) { return ESP_OK; }
inline esp_err_t esp_bt_gap_start_discovery(int, int, int) { ++fakeDiscoveryStarts; return fakeDiscoveryResult; }
inline esp_err_t esp_bt_gap_cancel_discovery() { ++fakeDiscoveryCancels; return ESP_OK; }
