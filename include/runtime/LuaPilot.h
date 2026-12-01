#pragma once
#ifdef ARCADE_LUA_PILOT
#include "LuaGameRuntime.h"
#include "TftGraphics.h"

namespace arcade::runtime {
// Temporary migration adapter: one generic runtime, native fallback in main.
// Delete this pilot-specific selector when the dynamic catalog takes ownership.
class LuaPilot {
public:
  explicit LuaPilot(TFT_eSprite& sprite):graphics_(sprite),runtime_(64*1024){}
  bool startTower(uint32_t best);
  void stop() noexcept;
  bool active() const noexcept { return active_; }
  const Snapshot& snapshot() const noexcept { return snapshot_; }
  bool input();
  bool tick();
  bool render(const ::battery::Status& status);
  bool takeRecord(uint32_t& best);
private:
  bool check(Result result);
  bool refresh();
  TftGraphics graphics_;
  LuaGameRuntime runtime_;
  Snapshot snapshot_{};
  bool active_=false;
};
}
#endif
