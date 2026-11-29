#pragma once
#include "BatteryGauge.h"
#include <stdint.h>

namespace battery {
class Monitor {
public:
  void begin();
  void update(uint32_t nowMs);
  Status status() const { return gauge_.status(); }
private:
  Gauge gauge_;
  uint32_t lastReadMs_ = 0;
  bool hasRead_ = false;
};
} // namespace battery
