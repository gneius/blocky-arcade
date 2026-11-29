#pragma once
#include <stdint.h>

namespace battery {

// Battery capacity is estimated from open-circuit voltage of a 1-cell LiPo.
// This is NOT a fuel gauge or charging-state detector.
struct Status {
  bool available = false;       // False if reading is absent or implausible.
  int millivolts = 0;           // Estimated PACK voltage, not GPIO voltage.
  uint8_t percent = 0;          // 0–100%, approximate.
};

class Gauge {
public:
  // Pure conversion and filtering, can be tested without ESP32 hardware.
  // Calling accept() with an implausible value hides stale battery information.
  void accept(int packMillivolts);
  Status status() const { return state_; }
  static uint8_t percentFromMillivolts(int packMillivolts);
private:
  Status state_{};
};

} // namespace battery
