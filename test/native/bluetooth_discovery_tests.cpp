// From the repository root (no ARCADE_NATIVE_TEST):
// g++ -std=c++17 -Wall -Wextra -Werror -Itest/native/bt_stubs -Iinclude src/BluetoothAudio.cpp test/native/bluetooth_discovery_tests.cpp -o bluetooth_discovery_tests
#include "BluetoothAudio.h"
#include <esp_a2dp_api.h>
#include <esp_gap_bt_api.h>
#include <cassert>
#include <cstring>
#include <cstdio>

namespace {
void discovery(const uint8_t (&address)[6], esp_bt_gap_dev_prop_t* properties, int count) {
  assert(fakeGapCallback);
  esp_bt_gap_cb_param_t event{};
  std::memcpy(event.disc_res.bda, address, 6);
  event.disc_res.num_prop = count;
  event.disc_res.prop = properties;
  fakeGapCallback(ESP_BT_GAP_DISC_RES_EVT, &event);
}

void stopped() {
  esp_bt_gap_cb_param_t event{};
  event.disc_st_chg.state = ESP_BT_GAP_DISCOVERY_STOPPED;
  fakeGapCallback(ESP_BT_GAP_DISC_STATE_CHANGED_EVT, &event);
}

void profileReady() {
  assert(fakeA2dpCallback);
  esp_a2d_cb_param_t event{};
  event.a2d_prof_stat.init_state = ESP_A2D_INIT_SUCCESS;
  fakeA2dpCallback(ESP_A2D_PROF_STATE_EVT, &event);
}

void disconnected(const uint8_t (&address)[6]) {
  esp_a2d_cb_param_t event{};
  std::memcpy(event.conn_stat.remote_bda, address, 6);
  event.conn_stat.state = ESP_A2D_CONNECTION_STATE_DISCONNECTED;
  fakeA2dpCallback(ESP_A2D_CONNECTION_STATE_EVT, &event);
}

void checkDevice(audio::BluetoothAudio& bt, unsigned index, const uint8_t (&address)[6], const char* name) {
  audio::Device device{};
  assert(bt.device(index, device));
  assert(std::memcmp(device.address, address, 6) == 0);
  assert(std::strcmp(device.name, name) == 0);
}
} // namespace

int main() {
  audio::BluetoothAudio bt;
  bt.begin();
  assert(fakeGapCallback && fakeA2dpCallback);

  // Inquiry must not wait for the asynchronous A2DP profile-ready event.
  bt.scan();
  assert(fakeDiscoveryStarts == 1);
  assert(bt.scanning());
  assert(!bt.scanFailed());
  bt.update();
  assert(fakeDiscoveryStarts == 1);

  const uint8_t earbuds[6] = {0x10, 0x20, 0x30, 0x40, 0x50, 0x60};
  const uint8_t unknown[6] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66};
  const uint8_t noCod[6] = {0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff};
  const uint8_t eirOnly[6] = {1, 2, 3, 4, 5, 6};
  uint32_t headphoneCod = (4u << 8) | (6u << 2);
  char budsName[] = "Earbuds";
  esp_bt_gap_dev_prop_t budsProps[] = {
    {ESP_BT_GAP_DEV_PROP_COD, sizeof(headphoneCod), &headphoneCod},
    {ESP_BT_GAP_DEV_PROP_BDNAME, sizeof(budsName) - 1, budsName}
  };
  discovery(earbuds, budsProps, 2);
  // An unknown/non-audio class and no class at all are still inquiry results.
  uint32_t unknownCod = 0;
  char unknownName[] = "Unknown class";
  esp_bt_gap_dev_prop_t unknownProps[] = {
    {ESP_BT_GAP_DEV_PROP_COD, sizeof(unknownCod), &unknownCod},
    {ESP_BT_GAP_DEV_PROP_BDNAME, sizeof(unknownName) - 1, unknownName}
  };
  discovery(unknown, unknownProps, 2);
  discovery(noCod, nullptr, 0);
  uint8_t eir[] = {5, ESP_BT_EIR_TYPE_CMPL_LOCAL_NAME, 'B', 'u', 'd', 's', 0};
  esp_bt_gap_dev_prop_t eirProp[] = {{ESP_BT_GAP_DEV_PROP_EIR, sizeof(eir), eir}};
  discovery(eirOnly, eirProp, 1);
  assert(bt.deviceCount() == 4);
  checkDevice(bt, 0, earbuds, "Earbuds");
  checkDevice(bt, 1, unknown, "Unknown class");
  checkDevice(bt, 2, noCod, "AA:BB:CC:DD:EE:FF");
  checkDevice(bt, 3, eirOnly, "Buds");

  // Duplicate addresses update names in place, never shifting original indices.
  char updatedName[] = "Earbuds updated";
  esp_bt_gap_dev_prop_t update[] = {{ESP_BT_GAP_DEV_PROP_BDNAME, sizeof(updatedName) - 1, updatedName}};
  discovery(earbuds, update, 1);
  char resolvedName[] = "Resolved";
  esp_bt_gap_dev_prop_t resolved[] = {{ESP_BT_GAP_DEV_PROP_BDNAME, sizeof(resolvedName) - 1, resolvedName}};
  discovery(noCod, resolved, 1);
  assert(bt.deviceCount() == 4);
  checkDevice(bt, 0, earbuds, "Earbuds updated");
  checkDevice(bt, 1, unknown, "Unknown class");
  checkDevice(bt, 2, noCod, "Resolved");
  checkDevice(bt, 3, eirOnly, "Buds");
  audio::Device out{};
  assert(!bt.device(4, out));

  profileReady();
  // Selecting while scanning cancels inquiry; connecting waits for STOPPED.
  bt.connect(0);
  bt.update();
  assert(fakeDiscoveryCancels == 1);
  assert(fakeConnectCalls == 0);
  assert(bt.scanning());
  stopped();
  assert(!bt.scanning());
  bt.update();
  assert(fakeConnectCalls == 1 && std::memcmp(fakeConnectAddress, earbuds, 6) == 0);
  disconnected(earbuds);
  const uint8_t* addresses[] = {unknown, noCod, eirOnly};
  for (unsigned i = 1; i < 4; ++i) {
    bt.connect(i);
    bt.update();
    assert(fakeConnectCalls == i + 1);
    assert(std::memcmp(fakeConnectAddress, addresses[i - 1], 6) == 0);
    esp_a2d_cb_param_t event{};
    std::memcpy(event.conn_stat.remote_bda, addresses[i - 1], 6);
    event.conn_stat.state = ESP_A2D_CONNECTION_STATE_DISCONNECTED;
    fakeA2dpCallback(ESP_A2D_CONNECTION_STATE_EVT, &event);
  }
  bt.connect(4);
  bt.update();
  assert(fakeConnectCalls == 4);

  // Late inquiry results must not mutate a completed scan.
  const uint8_t late[6] = {9, 9, 9, 9, 9, 9};
  discovery(late, nullptr, 0);
  assert(bt.deviceCount() == 4);

  fakeDiscoveryResult = ESP_FAIL;
  bt.scan();
  assert(fakeDiscoveryStarts == 2);
  assert(!bt.scanning());
  assert(bt.scanFailed());
  assert(bt.deviceCount() == 0);
  fakeDiscoveryResult = ESP_OK;
  bt.scan();
  assert(fakeDiscoveryStarts == 3);
  assert(bt.scanning());
  assert(!bt.scanFailed());
  stopped();
  assert(!bt.scanning());
  assert(!bt.scanFailed());
  std::puts("Bluetooth discovery tests passed");
}
