#include "BluetoothAudio.h"

#ifdef ARCADE_NATIVE_TEST

namespace audio {
void BluetoothAudio::begin() {}
void BluetoothAudio::update() {}
void BluetoothAudio::scan() {}
bool BluetoothAudio::scanning() const { return false; }
unsigned BluetoothAudio::deviceCount() const { return 0; }
bool BluetoothAudio::device(unsigned, Device&) const { return false; }
void BluetoothAudio::connect(unsigned) {}
bool BluetoothAudio::connected() const { return false; }
void BluetoothAudio::setVolume(uint8_t percent) { volume_ = percent > 100 ? 100 : percent; }
uint8_t BluetoothAudio::volume() const { return volume_; }
void BluetoothAudio::play(uint16_t, uint16_t) {}
} // namespace audio

#else

#include <Arduino.h>
#include <Preferences.h>
#include <esp_bt.h>
#include <esp_a2dp_api.h>
#include <esp_bt_device.h>
#include <esp_bt_main.h>
#include <esp_gap_bt_api.h>
#include <freertos/FreeRTOS.h>
#include <freertos/portmacro.h>
#include <freertos/task.h>
#include <stdio.h>
#include <string.h>

namespace audio {
namespace {
constexpr unsigned kMaxDevices = 12;
constexpr uint32_t kSampleRate = 44100;
constexpr uint32_t kRetryMs = 10000;
constexpr uint32_t kCommandTimeoutMs = 20000;

enum class Link : uint8_t { Down, Connecting, Connected, Disconnecting };
enum class Media : uint8_t { Idle, Checking, Ready, Starting, Streaming };

// The IDF callbacks have no user argument. This backend therefore owns one
// process-wide source; all callback/loop shared state is guarded by this mux.
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
struct State {
  Device devices[kMaxDevices] = {};
  unsigned count = 0;
  bool initialized = false;
  bool profileReady = false;
  bool scanning = false;
  bool scanPending = false;
  bool cancelRequested = false;
  bool hasTarget = false;
  bool connectRequested = false;
  bool persistTarget = false;
  bool persistVolume = false;
  uint8_t target[6] = {};
  uint8_t persistedAddress[6] = {};
  uint8_t active[6] = {};
  uint8_t volume = 50;
  Link link = Link::Down;
  Media media = Media::Idle;
  uint32_t lastAttempt = 0;
  uint32_t commandAt = 0;
  uint32_t phase = 0;
  uint32_t increment = 0;
  uint32_t samplesLeft = 0;
  uint32_t toneGeneration = 0;
} state;
TaskHandle_t persistenceTask = nullptr;

bool sameAddress(const uint8_t* a, const uint8_t* b) {
  return memcmp(a, b, 6) == 0;
}

// Inquiry reports are hints, not an SDP guarantee. Accept an advertised Audio
// Sink UUID or common audio-output classes; reject unrelated AV devices.
bool outputClass(uint32_t cod) {
  if (esp_bt_gap_get_cod_major_dev(cod) != ESP_BT_COD_MAJOR_DEV_AV) return false;
  const uint32_t minor = esp_bt_gap_get_cod_minor_dev(cod);
  return minor == 1 || minor == 2 || (minor >= 4 && minor <= 8) || minor == 10;
}

void inspectEir(const uint8_t* data, unsigned size, char* name, bool& sink) {
  for (unsigned pos = 0; pos < size;) {
    const unsigned field = data[pos++];
    if (!field || field > size - pos) break;
    const uint8_t type = data[pos];
    const uint8_t* value = data + pos + 1;
    const unsigned length = field - 1;
    if ((type == ESP_BT_EIR_TYPE_CMPL_LOCAL_NAME ||
         (type == ESP_BT_EIR_TYPE_SHORT_LOCAL_NAME && !name[0])) && length) {
      const unsigned n = length < 32 ? length : 32;
      memcpy(name, value, n);
      name[n] = '\0';
    }
    if (type == ESP_BT_EIR_TYPE_CMPL_16BITS_UUID || type == ESP_BT_EIR_TYPE_INCMPL_16BITS_UUID) {
      for (unsigned i = 0; i + 1 < length; i += 2) {
        if (value[i] == 0x0b && value[i + 1] == 0x11) sink = true;
      }
    }
    pos += field;
  }
}

void gapCallback(esp_bt_gap_cb_event_t event, esp_bt_gap_cb_param_t* param) {
  if (!param) return;
  if (event == ESP_BT_GAP_DISC_RES_EVT) {
    char name[33] = {};
    bool sink = false;
    for (int i = 0; i < param->disc_res.num_prop; ++i) {
      const auto& prop = param->disc_res.prop[i];
      if (!prop.val || prop.len <= 0) continue;
      if (prop.type == ESP_BT_GAP_DEV_PROP_COD && prop.len >= int(sizeof(uint32_t))) {
        uint32_t cod;
        memcpy(&cod, prop.val, sizeof(cod));
        sink = sink || outputClass(cod);
      } else if (prop.type == ESP_BT_GAP_DEV_PROP_BDNAME) {
        unsigned n = static_cast<unsigned>(prop.len);
        if (n > 32) n = 32;
        memcpy(name, prop.val, n);
        name[n] = '\0';
      } else if (prop.type == ESP_BT_GAP_DEV_PROP_EIR) {
        inspectEir(static_cast<const uint8_t*>(prop.val), static_cast<unsigned>(prop.len), name, sink);
      }
    }
    if (!sink) return;
    if (!name[0]) {
      const auto* a = param->disc_res.bda;
      snprintf(name, sizeof(name), "%02X:%02X:%02X:%02X:%02X:%02X", a[0], a[1], a[2], a[3], a[4], a[5]);
    }
    portENTER_CRITICAL(&mux);
    if (state.scanning) {
      unsigned index = 0;
      while (index < state.count && !sameAddress(state.devices[index].address, param->disc_res.bda)) ++index;
      if (index < kMaxDevices) {
        if (index == state.count) ++state.count;
        memcpy(state.devices[index].address, param->disc_res.bda, 6);
        memcpy(state.devices[index].name, name, sizeof(name));
      }
    }
    portEXIT_CRITICAL(&mux);
  } else if (event == ESP_BT_GAP_DISC_STATE_CHANGED_EVT) {
    portENTER_CRITICAL(&mux);
    if (param->disc_st_chg.state == ESP_BT_GAP_DISCOVERY_STOPPED) {
      state.scanning = false;
      state.cancelRequested = false;
    }
    portEXIT_CRITICAL(&mux);
  } else if (event == ESP_BT_GAP_PIN_REQ_EVT) {
    esp_bt_pin_code_t pin = {};
    const uint8_t length = param->pin_req.min_16_digit ? 16 : 4;
    memset(pin, '0', length);
    esp_bt_gap_pin_reply(param->pin_req.bda, true, length, pin);
#if (BT_SSP_INCLUDED == TRUE)
  } else if (event == ESP_BT_GAP_CFM_REQ_EVT) {
    esp_bt_gap_ssp_confirm_reply(param->cfm_req.bda, true);
  } else if (event == ESP_BT_GAP_KEY_REQ_EVT) {
    // No keyboard is available for passkey entry.
    esp_bt_gap_ssp_passkey_reply(param->key_req.bda, false, 0);
#endif
  }
}

void a2dpCallback(esp_a2d_cb_event_t event, esp_a2d_cb_param_t* param) {
  if (!param) return;
  portENTER_CRITICAL(&mux);
  if (event == ESP_A2D_PROF_STATE_EVT) {
    state.profileReady = param->a2d_prof_stat.init_state == ESP_A2D_INIT_SUCCESS;
  } else if (event == ESP_A2D_CONNECTION_STATE_EVT && sameAddress(state.active, param->conn_stat.remote_bda)) {
    switch (param->conn_stat.state) {
      case ESP_A2D_CONNECTION_STATE_CONNECTING: state.link = Link::Connecting; break;
      case ESP_A2D_CONNECTION_STATE_CONNECTED:
        state.link = Link::Connected;
        state.media = Media::Idle;
        memcpy(state.persistedAddress, state.active, 6);
        state.persistTarget = true;
        state.commandAt = 0;
        break;
      case ESP_A2D_CONNECTION_STATE_DISCONNECTING: state.link = Link::Disconnecting; break;
      case ESP_A2D_CONNECTION_STATE_DISCONNECTED:
        state.link = Link::Down;
        state.media = Media::Idle;
        state.samplesLeft = 0;
        ++state.toneGeneration;
        state.lastAttempt = state.connectRequested ? millis() - kRetryMs : millis();
        break;
    }
  } else if (event == ESP_A2D_AUDIO_STATE_EVT && state.link == Link::Connected &&
             sameAddress(state.active, param->audio_stat.remote_bda)) {
    if (param->audio_stat.state == ESP_A2D_AUDIO_STATE_STARTED) state.media = Media::Streaming;
    else state.media = Media::Idle;
  } else if (event == ESP_A2D_MEDIA_CTRL_ACK_EVT && state.link == Link::Connected) {
    const bool ok = param->media_ctrl_stat.status == ESP_A2D_MEDIA_CTRL_ACK_SUCCESS;
    if (param->media_ctrl_stat.cmd == ESP_A2D_MEDIA_CTRL_CHECK_SRC_RDY && state.media == Media::Checking)
      state.media = ok ? Media::Ready : Media::Idle;
    else if (param->media_ctrl_stat.cmd == ESP_A2D_MEDIA_CTRL_START && state.media == Media::Starting)
      state.media = ok ? Media::Streaming : Media::Idle;
  }
  portEXIT_CRITICAL(&mux);
}

int32_t sourceData(uint8_t* data, int32_t length) {
  if (length <= 0 || !data) return 0; // -1 requests a flush
  uint32_t phase, increment, left, generation;
  uint8_t volume;
  bool connected;
  portENTER_CRITICAL(&mux);
  phase = state.phase;
  increment = state.increment;
  left = state.samplesLeft;
  generation = state.toneGeneration;
  volume = state.volume;
  connected = state.link == Link::Connected;
  portEXIT_CRITICAL(&mux);

  memset(data, 0, length);
  const int16_t amplitude = static_cast<int16_t>((12000 * unsigned(volume)) / 100);
  const unsigned frames = static_cast<unsigned>(length) / 4;
  for (unsigned i = 0; i < frames && left && connected; ++i, --left) {
    const int16_t sample = (phase & 0x80000000U) ? -amplitude : amplitude;
    // Explicit little-endian writes avoid assuming buffer alignment.
    const uint16_t value = static_cast<uint16_t>(sample);
    data[4 * i] = data[4 * i + 2] = static_cast<uint8_t>(value);
    data[4 * i + 1] = data[4 * i + 3] = static_cast<uint8_t>(value >> 8);
    phase += increment;
  }
  portENTER_CRITICAL(&mux);
  if (state.toneGeneration == generation) {
    state.phase = phase;
    state.samplesLeft = left;
  }
  portEXIT_CRITICAL(&mux);
  return length;
}

// NVS commits can erase flash, so never perform them in the game loop or a
// Bluetooth callback. A failed commit remains dirty and is retried later.
void persistSettings(void*) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(kRetryMs));
    bool saveVolume, saveTarget;
    uint8_t volume, target[6];
    portENTER_CRITICAL(&mux);
    saveVolume = state.persistVolume;
    saveTarget = state.persistTarget;
    volume = state.volume;
    memcpy(target, state.persistedAddress, 6);
    state.persistVolume = false;
    state.persistTarget = false;
    portEXIT_CRITICAL(&mux);
    if (!saveVolume && !saveTarget) continue;
    bool volumeOk = !saveVolume, targetOk = !saveTarget;
    Preferences prefs;
    if (prefs.begin("bt-audio", false)) {
      if (saveVolume) volumeOk = prefs.putUChar("volume", volume) == 1;
      if (saveTarget) targetOk = prefs.putBytes("address", target, 6) == 6;
      prefs.end();
    }
    portENTER_CRITICAL(&mux);
    if (!volumeOk) state.persistVolume = true;
    if (!targetOk) state.persistTarget = true;
    portEXIT_CRITICAL(&mux);
  }
}
} // namespace

void BluetoothAudio::begin() {
  portENTER_CRITICAL(&mux);
  const bool initialized = state.initialized;
  portEXIT_CRITICAL(&mux);
  if (initialized) return;
  Preferences prefs;
  uint8_t target[6] = {};
  uint8_t volume = 50;
  bool hasTarget = false;
  if (prefs.begin("bt-audio", true)) {
    volume = prefs.getUChar("volume", 50);
    if (volume > 100) volume = 100;
    hasTarget = prefs.getBytesLength("address") == sizeof(target) && prefs.getBytes("address", target, sizeof(target)) == sizeof(target);
    prefs.end();
  }
  portENTER_CRITICAL(&mux);
  state.volume = volume;
  state.hasTarget = hasTarget;
  memcpy(state.target, target, 6);
  state.lastAttempt = millis() - kRetryMs;
  portEXIT_CRITICAL(&mux);
  if (!persistenceTask)
    xTaskCreate(persistSettings, "bt-audio-nvs", 3072, nullptr, 1, &persistenceTask);

  const bool ownedController = esp_bt_controller_get_status() == ESP_BT_CONTROLLER_STATUS_IDLE;
  bool enabledController = false;
  if (ownedController) {
    esp_bt_controller_config_t config = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    if (esp_bt_controller_init(&config) != ESP_OK) return;
  }
  if (esp_bt_controller_get_status() == ESP_BT_CONTROLLER_STATUS_INITED) {
    if (esp_bt_controller_enable(ESP_BT_MODE_BTDM) != ESP_OK) {
      if (ownedController) esp_bt_controller_deinit();
      return;
    }
    enabledController = true;
  }
  if (esp_bt_controller_get_status() != ESP_BT_CONTROLLER_STATUS_ENABLED) {
    if (ownedController) esp_bt_controller_deinit();
    return;
  }

  bool ownedBluedroid = false;
  bool enabledBluedroid = false;
  if (esp_bluedroid_get_status() == ESP_BLUEDROID_STATUS_UNINITIALIZED) {
    if (esp_bluedroid_init() != ESP_OK) goto fail;
    ownedBluedroid = true;
  }
  if (esp_bluedroid_get_status() != ESP_BLUEDROID_STATUS_ENABLED) {
    if (esp_bluedroid_enable() != ESP_OK) goto fail;
    enabledBluedroid = true;
  }
  {
    esp_bt_pin_code_t pin = {};
    if (esp_bt_dev_set_device_name("Blocky Arcade") != ESP_OK ||
        esp_bt_gap_register_callback(gapCallback) != ESP_OK ||
        esp_a2d_register_callback(a2dpCallback) != ESP_OK ||
        esp_a2d_source_register_data_callback(sourceData) != ESP_OK ||
        esp_bt_gap_set_pin(ESP_BT_PIN_TYPE_VARIABLE, 0, pin) != ESP_OK ||
        esp_bt_gap_set_scan_mode(ESP_BT_CONNECTABLE, ESP_BT_NON_DISCOVERABLE) != ESP_OK)
      goto fail;
#if (BT_SSP_INCLUDED == TRUE)
    esp_bt_io_cap_t capability = ESP_BT_IO_CAP_NONE;
    if (esp_bt_gap_set_security_param(ESP_BT_SP_IOCAP_MODE, &capability, sizeof(capability)) != ESP_OK) goto fail;
#endif
    if (esp_a2d_source_init() != ESP_OK) goto fail;
  }
  portENTER_CRITICAL(&mux);
  state.initialized = true;
  portEXIT_CRITICAL(&mux);
  return;
fail:
  if (enabledBluedroid) esp_bluedroid_disable();
  if (ownedBluedroid) esp_bluedroid_deinit();
  if (enabledController) esp_bt_controller_disable();
  if (ownedController) esp_bt_controller_deinit();
}

void BluetoothAudio::update() {
  const uint32_t now = millis();
  portENTER_CRITICAL(&mux);
  const bool startPendingScan = state.scanPending && state.initialized && state.profileReady;
  if (startPendingScan) state.scanPending = false;
  portEXIT_CRITICAL(&mux);
  if (startPendingScan) scan();

  enum class Action { None, Cancel, Connect, Disconnect, Check, Start } action = Action::None;
  uint8_t address[6] = {};
  Link previousLink = Link::Down;
  portENTER_CRITICAL(&mux);
  if (state.initialized && state.profileReady) {
    const bool switching = state.hasTarget && state.link != Link::Down && !sameAddress(state.target, state.active);
    if (state.link == Link::Connected && !switching && !state.scanning)
      state.connectRequested = false;
    if ((switching || state.connectRequested) && state.scanning && !state.cancelRequested) {
      state.cancelRequested = true;
      action = Action::Cancel;
    } else if (switching && !state.scanning && state.link == Link::Connected) {
      memcpy(address, state.active, 6);
      previousLink = state.link;
      state.samplesLeft = 0;
      ++state.toneGeneration;
      state.link = Link::Disconnecting;
      state.commandAt = now;
      action = Action::Disconnect;
    } else if (!state.scanning && (state.link == Link::Connecting || state.link == Link::Disconnecting) &&
               uint32_t(now - state.commandAt) >= kCommandTimeoutMs) {
      memcpy(address, state.active, 6);
      previousLink = state.link;
      state.link = Link::Disconnecting;
      state.commandAt = now;
      action = Action::Disconnect;
    } else if (state.link == Link::Down && state.hasTarget && !state.scanning &&
               (state.connectRequested || uint32_t(now - state.lastAttempt) >= kRetryMs)) {
      memcpy(address, state.target, 6);
      memcpy(state.active, address, 6);
      state.link = Link::Connecting;
      state.connectRequested = false;
      state.commandAt = state.lastAttempt = now;
      action = Action::Connect;
    } else if (state.link == Link::Connected && !switching) {
      if ((state.media == Media::Checking || state.media == Media::Starting) &&
          uint32_t(now - state.commandAt) >= kCommandTimeoutMs) state.media = Media::Idle;
      if (state.media == Media::Ready) {
        state.media = Media::Starting;
        state.commandAt = now;
        action = Action::Start;
      } else if (state.media == Media::Idle && uint32_t(now - state.commandAt) >= 1000) {
        state.media = Media::Checking;
        state.commandAt = now;
        action = Action::Check;
      }
    }
  }
  portEXIT_CRITICAL(&mux);

  esp_err_t result = ESP_OK;
  if (action == Action::Cancel) result = esp_bt_gap_cancel_discovery();
  else if (action == Action::Connect) result = esp_a2d_source_connect(address);
  else if (action == Action::Disconnect) result = esp_a2d_source_disconnect(address);
  else if (action == Action::Check) result = esp_a2d_media_ctrl(ESP_A2D_MEDIA_CTRL_CHECK_SRC_RDY);
  else if (action == Action::Start) result = esp_a2d_media_ctrl(ESP_A2D_MEDIA_CTRL_START);
  if (result != ESP_OK) {
    portENTER_CRITICAL(&mux);
    if (action == Action::Cancel) state.cancelRequested = false;
    else if (action == Action::Connect && state.link == Link::Connecting) state.link = Link::Down;
    else if (action == Action::Disconnect && state.link == Link::Disconnecting) state.link = previousLink;
    else if (action == Action::Check && state.media == Media::Checking) state.media = Media::Idle;
    else if (action == Action::Start && state.media == Media::Starting) state.media = Media::Idle;
    portEXIT_CRITICAL(&mux);
  }
}

void BluetoothAudio::scan() {
  portENTER_CRITICAL(&mux);
  const bool start = state.initialized && state.profileReady && !state.scanning;
  if (state.initialized && !state.profileReady) state.scanPending = true;
  if (start) {
    state.count = 0;
    state.scanning = true;
    state.cancelRequested = false;
  }
  portEXIT_CRITICAL(&mux);
  if (start && esp_bt_gap_start_discovery(ESP_BT_INQ_MODE_GENERAL_INQUIRY, 8, 0) != ESP_OK) {
    portENTER_CRITICAL(&mux);
    state.scanning = false;
    portEXIT_CRITICAL(&mux);
  }
}

bool BluetoothAudio::scanning() const {
  portENTER_CRITICAL(&mux); const bool result = state.scanning || state.scanPending; portEXIT_CRITICAL(&mux); return result;
}
unsigned BluetoothAudio::deviceCount() const {
  portENTER_CRITICAL(&mux); const unsigned result = state.count; portEXIT_CRITICAL(&mux); return result;
}
bool BluetoothAudio::device(unsigned index, Device& out) const {
  portENTER_CRITICAL(&mux);
  const bool found = index < state.count;
  if (found) out = state.devices[index];
  portEXIT_CRITICAL(&mux);
  return found;
}
void BluetoothAudio::connect(unsigned index) {
  portENTER_CRITICAL(&mux);
  if (index < state.count) {
    memcpy(state.target, state.devices[index].address, 6);
    state.hasTarget = true;
    state.connectRequested = true;
    // Persist only after the selected sink actually connects.
    state.lastAttempt = millis() - kRetryMs;
  }
  portEXIT_CRITICAL(&mux);
  if (persistenceTask) xTaskNotifyGive(persistenceTask);
}
bool BluetoothAudio::connected() const {
  portENTER_CRITICAL(&mux); const bool result = state.link == Link::Connected; portEXIT_CRITICAL(&mux); return result;
}
void BluetoothAudio::setVolume(uint8_t percent) {
  if (percent > 100) percent = 100;
  portENTER_CRITICAL(&mux);
  if (state.volume != percent) { state.volume = percent; state.persistVolume = true; }
  portEXIT_CRITICAL(&mux);
  if (persistenceTask) xTaskNotifyGive(persistenceTask);
}
uint8_t BluetoothAudio::volume() const {
  portENTER_CRITICAL(&mux); const uint8_t result = state.volume; portEXIT_CRITICAL(&mux); return result;
}
void BluetoothAudio::play(uint16_t frequency, uint16_t durationMs) {
  portENTER_CRITICAL(&mux);
  if (state.link == Link::Connected && frequency && durationMs) {
    state.phase = 0;
    state.increment = static_cast<uint32_t>((uint64_t(frequency) << 32) / kSampleRate);
    state.samplesLeft = uint32_t(durationMs) * kSampleRate / 1000;
    ++state.toneGeneration;
  }
  portEXIT_CRITICAL(&mux);
}
} // namespace audio
#endif
