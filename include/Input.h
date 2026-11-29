#pragma once
#include <stdint.h>

// Hardware-independent debouncer: high/low sampling happens in main.cpp.
class Button {
public:
  void begin(bool rawLow, uint32_t now) {
    raw_ = stable_ = rawLow;
    changedAt_ = pressedAt_ = now;
    pressedEdge_ = releasedEdge_ = longEdge_ = false;
    longFired_ = false;
  }
  void poll(bool rawLow, uint32_t now, uint32_t debounce = 28, uint32_t hold = 1200) {
    if (rawLow != raw_) { raw_ = rawLow; changedAt_ = now; }
    if (raw_ != stable_ && now - changedAt_ >= debounce) {
      stable_ = raw_;
      if (stable_) { pressedEdge_ = true; pressedAt_ = now; longFired_ = false; }
      else { releasedEdge_ = true; }
    }
    if (stable_ && !longFired_ && now - pressedAt_ >= hold) {
      longFired_ = true;
      longEdge_ = true;
    }
  }
  bool press() { bool v = pressedEdge_; pressedEdge_ = false; return v; }
  bool release() { bool v = releasedEdge_; releasedEdge_ = false; return v; }
  bool heldLong() { bool v = longEdge_; longEdge_ = false; return v; }
  bool longConsumed() const { return longFired_; }
  bool down() const { return stable_; }
private:
  bool raw_ = false;
  bool stable_ = false;
  bool pressedEdge_ = false;
  bool releasedEdge_ = false;
  bool longEdge_ = false;
  bool longFired_ = false;
  uint32_t changedAt_ = 0;
  uint32_t pressedAt_ = 0;
};
