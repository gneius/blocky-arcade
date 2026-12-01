#ifdef ARCADE_LUA_ARCADE
#include "runtime/GameLauncher.h"
#include <Arduino.h>
#include <esp_system.h>
#include <algorithm>
#include <cstring>
#include <cstdio>
namespace arcade::runtime {
namespace {
class MemorySource final : public ISource {
public:
  MemorySource(const uint8_t* data,size_t size):data_(data),remaining_(size){}
  Result read(uint8_t* out,size_t capacity,size_t& count) override {
    count=std::min(remaining_,capacity);
    if(count) { std::memcpy(out,data_,count); data_+=count; remaining_-=count; }
    return Result::Ok;
  }
private:
  const uint8_t* data_;
  size_t remaining_;
};
}
void GameLauncher::begin() {
  legacyOpen_=legacy_.begin("blockyarcade",false);
  if(legacyOpen_) {
    Preferences old;
    if(old.begin("blocky-bird",true)) {
      for(unsigned i=0;i<2;++i) {
        char from[8],to[5];
        snprintf(from,sizeof(from),"best%u",i); snprintf(to,sizeof(to),"b%u",i);
        const auto score=old.getUInt(from,0);
        if(score>legacy_.getUInt(to,0)) legacy_.putUInt(to,score);
      }
      old.end();
    }
  }
  seeds_[3]=micros()^0xA463C9EDu;
  seeds_[4]=micros()^0x5389182Bu;
  seeds_[5]=micros()^0x9C8D217Bu;
}
Session& GameLauncher::session() {
  return choice_.isBuiltin()?builtins_[choice_.builtin]:users_[choice_.slot];
}
void GameLauncher::resetUserSessions() {
  for(auto& item:users_) item=Session{};
}
uint32_t GameLauncher::readBest() {
  if(choice_.isBuiltin()) return legacyOpen_?legacy_.getUInt(choice_.scoreKey,0):0;
  char name[16]; snprintf(name,sizeof(name),"u_%s",choice_.packageId);
  userOpen_=user_.begin(name,false);
  return userOpen_?user_.getUInt(choice_.scoreKey,0):0;
}
void GameLauncher::close() {
  active_=false; runtime_.unload();
  if(userOpen_) { user_.end(); userOpen_=false; }
}
bool GameLauncher::check(Result result) {
  if(result==Result::Ok) return true;
  error_=result;
  Serial.printf("Lua error=%u game=%s VM peak=%u heap=%lu\n",unsigned(result),
    choice_.title?choice_.title:"unknown",unsigned(runtime_.memory().peak()),
    static_cast<unsigned long>(ESP.getFreeHeap()));
  close(); return false;
}
bool GameLauncher::load(const GameChoice& choice) {
  stop();
  choice_=choice; error_=Result::Ok;
  if(!choice.worldId||!choice.packageId||!choice.scoreKey||
     (!choice.isBuiltin()&&choice.slot>=PackageStore::Slots)) return check(Result::InvalidArgument);
  best_=readBest();
  Result loaded=Result::IoError;
  if(choice.isBuiltin()) {
    const uintptr_t first=reinterpret_cast<uintptr_t>(choice.start),last=reinterpret_cast<uintptr_t>(choice.end);
    if(last>first) {
      MemorySource source(choice.start,size_t(last-first));
      loaded=runtime_.load(source);
    }
  } else {
    auto file=store_.openSource(choice.slot);
    if(file) {
      FileSource source(file,store_.entry(choice.slot).manifest.sourceBytes);
      loaded=runtime_.load(source);
      file.close();
    }
  }
  if(!check(loaded)) return false;
  StartContext context{};
  if(std::strlen(choice.worldId)>MaxWorldId) return check(Result::InvalidArgument);
  std::strcpy(context.world.id,choice.worldId);
  context.world.variant=choice.variant;
  context.world.orientation=choice.orientation; context.world.controls=choice.controls;
  context.best=best_; context.previous=session();
  context.seed=choice.isBuiltin()?seeds_[choice.builtin]:esp_random();
  // The native cold boot called ready() once for each game before selection.
  // Lazy priming reproduces that RNG/bag consumption without six live VMs.
  if(choice.isBuiltin()&&context.previous.size==0) {
    if(!check(runtime_.initialize(context))||!check(runtime_.exportSession(context.previous))) return false;
  }
  if(!check(runtime_.initialize(context))) return false;
  active_=true;
  Serial.printf("Lua loaded %s VM=%u peak=%u heap=%lu\n",choice.title,unsigned(runtime_.memory().used()),
    unsigned(runtime_.memory().peak()),static_cast<unsigned long>(ESP.getFreeHeap()));
  return true;
}
void GameLauncher::stop() {
  if(active_&&saveRecord()&&active_) {
    Session next{};
    if(runtime_.exportSession(next)==Result::Ok) session()=next;
  }
  close();
}
bool GameLauncher::input(Event event,uint8_t held) { return active_&&check(runtime_.input(event,held)); }
bool GameLauncher::tick() { return active_&&check(runtime_.tick()); }
bool GameLauncher::render(IGraphics& graphics) { return active_&&check(runtime_.render(graphics)); }
bool GameLauncher::snapshot(Snapshot& out) { return active_&&check(runtime_.snapshot(out)); }
bool GameLauncher::saveRecord() {
  if(!active_) return true;
  Record record{};
  if(!check(runtime_.takeRecord(record))) return false;
  if(!record.dirty||record.best<=best_) return true;
  best_=record.best;
  if(choice_.isBuiltin()) {
    if(legacyOpen_&&legacy_.putUInt(choice_.scoreKey,best_)!=sizeof(uint32_t)) Serial.println("Legacy score write failed");
  } else if(userOpen_&&user_.putUInt(choice_.scoreKey,best_)!=sizeof(uint32_t)) Serial.println("User score write failed");
  return true;
}
}
#endif
