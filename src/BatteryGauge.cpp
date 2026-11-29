#include "BatteryGauge.h"

namespace battery {

uint8_t Gauge::percentFromMillivolts(int mv) {
  // Deliberately conservative, piecewise 1S Li-ion/LiPo approximation.
  // Load, age, temperature and charging all change voltage vs. actual SOC.
  struct Point { int mv; uint8_t pct; };
  static constexpr Point curve[] = {
    {3000, 0}, {3250, 3}, {3400, 8}, {3500, 13},
    {3600, 22}, {3700, 36}, {3750, 48}, {3800, 58},
    {3850, 67}, {3900, 77}, {4000, 89}, {4100, 96}, {4200, 100}
  };
  if (mv <= curve[0].mv) return 0;
  constexpr unsigned count = sizeof(curve) / sizeof(curve[0]);
  for (unsigned i = 1; i < count; ++i) {
    if (mv > curve[i].mv) continue;
    const int span = curve[i].mv - curve[i - 1].mv;
    const int rise = int(curve[i].pct) - int(curve[i - 1].pct);
    return static_cast<uint8_t>(int(curve[i - 1].pct) +
                                (mv - curve[i - 1].mv) * rise / span);
  }
  return 100;
}

void Gauge::accept(int mv) {
  // 1-cell LiPo range. On USB power with NO attached battery, an invalid
  // floating/supply reading must not be presented as an actual percentage.
  if (mv < 2700 || mv > 4350) {
    state_ = Status{};
    return;
  }
  // Low-pass filter ADC noise; next update occurs once per 10s.
  if (state_.available) mv = (state_.millivolts * 3 + mv + 2) / 4;
  state_.available = true;
  state_.millivolts = mv;
  state_.percent = percentFromMillivolts(mv);
}

} // namespace battery
