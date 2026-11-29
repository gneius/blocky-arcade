#pragma once
#include <stdint.h>

namespace power {
enum class Phase : uint8_t { Awake, Screensaver, DeepSleepDue };

// Platform-neutral inactivity policy. "Idle" means no gameplay in progress.
// The deep-sleep threshold is measured from LAST user activity, not from
// the start of the screensaver. millis() wraparound is supported.
class IdlePower {
 public:
  IdlePower(uint32_t saverMs, uint32_t sleepMs)
    : saverMs_(saverMs), sleepMs_(sleepMs) {}
  void begin(uint32_t now) { lastActivity_ = now; phase_ = Phase::Awake; }
  void activity(uint32_t now) { lastActivity_ = now; phase_ = Phase::Awake; }
  Phase update(uint32_t now, bool idleEligible) {
    if (!idleEligible) { activity(now); return phase_; }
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
