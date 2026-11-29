#include "BatteryGauge.h"
#include "BatteryMonitor.h"
#include "Config.h"
#include <Arduino.h>
#include <cassert>
#include <iostream>

int main() {
  using namespace battery;
  static_assert(cfg::PinBatterySense != cfg::PinLower && cfg::PinBatterySense != cfg::PinUpper,
                "Battery ADC conflicts with game buttons");
  static_assert(cfg::PinBatteryEnable != cfg::PinBL, "Battery sense conflicts with display");
  assert(Gauge::percentFromMillivolts(2000) == 0);
  assert(Gauge::percentFromMillivolts(3000) == 0);
  assert(Gauge::percentFromMillivolts(3700) == 36);
  assert(Gauge::percentFromMillivolts(3800) == 58);
  assert(Gauge::percentFromMillivolts(4200) == 100);
  assert(Gauge::percentFromMillivolts(5000) == 100);
  for (int mv = 2700; mv < 4300; ++mv)
    assert(Gauge::percentFromMillivolts(mv) <= Gauge::percentFromMillivolts(mv + 1));

  Gauge g;
  assert(!g.status().available);
  g.accept(3800);
  assert(g.status().available && g.status().millivolts == 3800 && g.status().percent == 58);
  g.accept(4200);
  assert(g.status().millivolts == 3900 && g.status().percent == 77); // 25% smoothing
  g.accept(4900);
  assert(!g.status().available && g.status().millivolts == 0);
  g.accept(2000);
  assert(!g.status().available);
  g.accept(2800);
  assert(g.status().available && g.status().percent == 0);

  Monitor m;
  m.begin();
  assert(pinValues[cfg::PinBatteryEnable] == LOW);
  batteryAdcMilliVolts = 1950; // GPIO34 reads ~1.95V => LiPo ~3.90V
  batteryAdcReads = 0;
  m.update(1000);
  assert(batteryAdcReads == 8);
  assert(m.status().available && m.status().millivolts == 3900);
  assert(pinValues[cfg::PinBatteryEnable] == LOW);
  m.update(1001);
  assert(batteryAdcReads == 8); // 10 sec throttling
  m.update(11000);
  assert(batteryAdcReads == 16);
  batteryAdcMilliVolts = 0;
  m.update(21000);
  assert(!m.status().available);
  assert(pinValues[cfg::PinBatteryEnable] == LOW);
  std::cout << "PASS Battery: voltage curve, filtering, invalid readings, ADC divider, periodic sampling\n";
}
