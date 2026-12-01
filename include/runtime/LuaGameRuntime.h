#pragma once
#include "GameRuntime.h"
#include "LuaVm.h"

namespace arcade::runtime {
// One VM, one source module, one owner task. No hardware dependencies.
class LuaGameRuntime final : public IGameRuntime {
public:
  explicit LuaGameRuntime(size_t heapLimit, IToneOutput* audio=nullptr) : vm_(heapLimit), audio_(audio) {}
  Result load(ISource& source) override;
  Result initialize(const StartContext& context) override;
  Result input(Event event,uint8_t heldMask) override;
  Result tick() override;
  Result render(IGraphics& graphics) override;
  Result snapshot(Snapshot& out) override;
  Result takeRecord(Record& out) override;
  Result exportSession(Session& out) override;
  void unload() noexcept override;
  const BoundedAllocator& memory() const noexcept { return vm_.memory(); }
private:
  enum class Operation { Init, Input, Tick, Render, Snapshot, Record, Session };
  enum class Draw { Clear, FillRect, Rect, Line, Circle, Pixel, Text };
  struct Call {
    LuaGameRuntime* owner;
    Operation op;
    const StartContext* start=nullptr;
    Event event=Event::None;
    uint8_t held=0;
    void* output=nullptr;
  };
  Result invoke(Call& call);
  Result status(int code) const;
  static int sandbox(lua_State* L);
  static int registerModule(lua_State* L);
  static int dispatch(lua_State* L);
  static int draw(lua_State* L);
  static int float32(lua_State* L);
  static int battery(lua_State* L);
  static int tone(lua_State* L);
  static int audioAvailable(lua_State* L);
  static int safeToString(lua_State* L);
  LuaVm vm_;
  int module_=LUA_NOREF;
  bool healthy_=false, initialized_=false;
  IGraphics* graphics_=nullptr;
  IToneOutput* audio_=nullptr;
  ControlProfile profile_=ControlProfile::ActionOnly;
  bool soundAllowed_=false;
  uint8_t toneCooldown_=0;
  uint32_t drawWork_=0, drawCalls_=0;
  Result drawError_=Result::Ok;
};
} // namespace arcade::runtime
