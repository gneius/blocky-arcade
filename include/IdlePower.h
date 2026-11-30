#pragma once
#include <stdint.h>

namespace power {
enum class Phase : uint8_t { Awake, Screensaver, DeepSleepDue };

// Platform-neutral button-inactivity policy. Game state, movement, drawing,
// scores and automatic events never reset the countdown. The only activity
// signal comes from physical buttons; long held presses still count as input.
// 30/60-second thresholds both measure from the latest button activity.
// Unsigned millis() subtraction intentionally supports wraparound.
class IdlePower {
 public:
  IdlePower(uint32_t saverMs, uint32_t sleepMs)
    : saverMs_(saverMs), sleepMs_(sleepMs) {}
  void begin(uint32_t now) { lastActivity_ = now; phase_ = Phase::Awake; }
  void activity(uint32_t now) { lastActivity_ = now; phase_ = Phase::Awake; }
  Phase update(uint32_t now) {
    const uint32_t elapsed = now - lastActivity_;
    phase_ = elapsed >= sleepMs_ ? Phase::DeepSleepDue
           : elapsed >= saverMs_ ? Phase::Screensaver
           : Phase::Awake;
    return phase_;
  }
  Phase phase() const { return phase_; }
  uint32_t idleMs(uint32_t now) const { return now - lastActivity_; }
 private:
  uint32_t saverMs_ = 30000;
  uint32_t sleepMs_ = 60000;
  uint32_t lastActivity_ = 0;
  Phase phase_ = Phase::Awake;
};
} // namespace power
