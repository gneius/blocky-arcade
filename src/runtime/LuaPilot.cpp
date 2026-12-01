#ifdef ARCADE_LUA_PILOT
#include "runtime/LuaPilot.h"
#include <Arduino.h>
#include <algorithm>
#include <cstring>
extern const uint8_t towerStart[] asm("_binary_games_tower_stack_main_lua_start");
extern const uint8_t towerEnd[] asm("_binary_games_tower_stack_main_lua_end");
namespace arcade::runtime {
namespace {
class MemorySource final : public ISource {
public:
  MemorySource(const uint8_t* bytes,size_t length):bytes_(bytes),remaining_(length){}
  Result read(uint8_t* dst,size_t capacity,size_t& count) override {
    count=std::min(capacity,remaining_);
    if(count) { std::memcpy(dst,bytes_,count); bytes_+=count; remaining_-=count; }
    return Result::Ok;
  }
private:
  const uint8_t* bytes_;
  size_t remaining_;
};
}
bool LuaPilot::check(Result result) {
  if(result==Result::Ok) return true;
  Serial.printf("Lua pilot error=%u heap=%lu; returning to native READY\n",unsigned(result),static_cast<unsigned long>(ESP.getFreeHeap()));
  stop(); return false;
}
bool LuaPilot::refresh() { return check(runtime_.snapshot(snapshot_)); }
bool LuaPilot::startTower(uint32_t best) {
  stop();
  const uintptr_t begin=reinterpret_cast<uintptr_t>(towerStart);
  const uintptr_t end=reinterpret_cast<uintptr_t>(towerEnd);
  if(end<begin) return false;
  MemorySource source(towerStart,size_t(end-begin));
  StartContext context{}; std::strcpy(context.world.id,"tower_foundry"); context.best=best;
  if(!check(runtime_.load(source))||!check(runtime_.initialize(context))||!refresh()) return false;
  active_=true;
  Serial.printf("Lua Tower READY: VM=%u peak=%u heap=%lu\n",unsigned(runtime_.memory().used()),
    unsigned(runtime_.memory().peak()),static_cast<unsigned long>(ESP.getFreeHeap()));
  return true;
}
void LuaPilot::stop() noexcept { active_=false; runtime_.unload(); snapshot_=Snapshot{}; }
bool LuaPilot::input() { return active_&&check(runtime_.input(Event::Action,0))&&refresh(); }
bool LuaPilot::tick() { return active_&&check(runtime_.tick())&&refresh(); }
bool LuaPilot::render(const ::battery::Status& status) {
  graphics_.setBattery(status);
  return active_&&check(runtime_.render(graphics_));
}
bool LuaPilot::takeRecord(uint32_t& best) {
  Record record{};
  if(!active_||!check(runtime_.takeRecord(record))||!record.dirty) return false;
  best=record.best; return true;
}
} // namespace arcade::runtime
#endif
