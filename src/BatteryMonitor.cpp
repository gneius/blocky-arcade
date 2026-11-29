#include "BatteryMonitor.h"
#include "Config.h"
#include <Arduino.h>

namespace battery {
void Monitor::begin() {
  if (!cfg::BatterySenseEnabled) return;
  pinMode(cfg::PinBatteryEnable, OUTPUT);
  digitalWrite(cfg::PinBatteryEnable, LOW); // Divider off between samples.
  pinMode(cfg::PinBatterySense, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(cfg::PinBatterySense, ADC_11db);
}

void Monitor::update(uint32_t nowMs) {
  if (!cfg::BatterySenseEnabled) return;
  if (hasRead_ && uint32_t(nowMs - lastReadMs_) < cfg::BatterySampleIntervalMs) return;
  lastReadMs_ = nowMs;
  hasRead_ = true;

  digitalWrite(cfg::PinBatteryEnable, HIGH); // LILYGO GPIO14 switches divider ON.
  delay(2);                                 // Allow voltage divider to settle.
  (void)analogReadMilliVolts(cfg::PinBatterySense); // Discard initial conversion.
  uint32_t samples[7];
  for (uint8_t i = 0; i < 7; ++i) {
    samples[i] = analogReadMilliVolts(cfg::PinBatterySense);
  }
  digitalWrite(cfg::PinBatteryEnable, LOW);

  // Median rejects transient noise without blocking the game for long.
  for (unsigned i = 1; i < 7; ++i) {
    const uint32_t v = samples[i];
    unsigned j = i;
    while (j > 0 && samples[j - 1] > v) {
      samples[j] = samples[j - 1];
      --j;
    }
    samples[j] = v;
  }
  // analogReadMilliVolts measures the divided ADC voltage (GPIO34).
  // The board has a 1:2 divider; factor is configurable for clones.
  const int packMv = static_cast<int>(samples[3] *
      cfg::BatteryDividerRatio * cfg::BatteryVoltageCalibration + 0.5f);
  gauge_.accept(packMv);
}
} // namespace battery
