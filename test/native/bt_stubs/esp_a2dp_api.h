#pragma once
#include "esp_bt.h"
enum esp_a2d_cb_event_t { ESP_A2D_PROF_STATE_EVT, ESP_A2D_CONNECTION_STATE_EVT, ESP_A2D_AUDIO_STATE_EVT, ESP_A2D_MEDIA_CTRL_ACK_EVT };
enum esp_a2d_connection_state_t { ESP_A2D_CONNECTION_STATE_DISCONNECTED, ESP_A2D_CONNECTION_STATE_CONNECTING, ESP_A2D_CONNECTION_STATE_CONNECTED, ESP_A2D_CONNECTION_STATE_DISCONNECTING };
constexpr int ESP_A2D_INIT_SUCCESS = 0;
constexpr int ESP_A2D_AUDIO_STATE_STARTED = 1;
constexpr int ESP_A2D_MEDIA_CTRL_ACK_SUCCESS = 0;
constexpr int ESP_A2D_MEDIA_CTRL_CHECK_SRC_RDY = 0;
constexpr int ESP_A2D_MEDIA_CTRL_START = 1;
struct esp_a2d_cb_param_t {
  struct { int init_state; } a2d_prof_stat;
  struct { esp_bd_addr_t remote_bda; esp_a2d_connection_state_t state; } conn_stat;
  struct { esp_bd_addr_t remote_bda; int state; } audio_stat;
  struct { int status; int cmd; } media_ctrl_stat;
};
using esp_a2d_cb_t = void (*)(esp_a2d_cb_event_t, esp_a2d_cb_param_t*);
inline esp_a2d_cb_t fakeA2dpCallback = nullptr;
inline unsigned fakeConnectCalls = 0;
inline uint8_t fakeConnectAddress[6] = {};
inline esp_err_t esp_a2d_register_callback(esp_a2d_cb_t cb) { fakeA2dpCallback = cb; return ESP_OK; }
inline esp_err_t esp_a2d_source_register_data_callback(int32_t (*)(uint8_t*, int32_t)) { return ESP_OK; }
inline esp_err_t esp_a2d_source_init() { return ESP_OK; }
inline esp_err_t esp_a2d_source_connect(uint8_t* address) { ++fakeConnectCalls; memcpy(fakeConnectAddress, address, 6); return ESP_OK; }
inline esp_err_t esp_a2d_source_disconnect(uint8_t*) { return ESP_OK; }
inline esp_err_t esp_a2d_media_ctrl(int) { return ESP_OK; }
