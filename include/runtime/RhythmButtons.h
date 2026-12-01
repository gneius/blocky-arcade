#pragma once
#include <stdint.h>
namespace arcade::runtime {
// Debounced mask snapshots, not legacy actions. No chord suppression or repeat.
// On selection/resume require a released baseline before sending the next edge.
class RhythmButtons {
public:
  void reset() noexcept { armed_=false; last_=0; }
  bool update(uint8_t held, bool enabled, uint8_t& out) noexcept {
    if(!enabled) { reset(); return false; }
    held &= 3;
    if(!armed_) { if(held==0) armed_=true; return false; }
    if(held==last_) return false;
    last_=held; out=held; return true;
  }
private:
  bool armed_=false;
  uint8_t last_=0;
};
}
