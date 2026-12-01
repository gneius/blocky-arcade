#pragma once
#ifdef ARCADE_LUA_ARCADE
#include "GameCatalog.h"
#include "PackageStore.h"
#include "LuaGameRuntime.h"
#include <Preferences.h>

namespace arcade::runtime {
class GameLauncher {
public:
  GameLauncher(PackageStore& store,LuaGameRuntime& runtime):store_(store),runtime_(runtime){}
  void begin();
  bool load(const GameChoice& choice);
  void stop();
  bool active() const { return active_; }
  bool input(Event event,uint8_t held);
  bool tick();
  bool render(IGraphics& graphics);
  bool saveRecord();
  bool snapshot(Snapshot& out);
  void resetUserSessions();
  Result error() const { return error_; }
private:
  bool check(Result result);
  void close();
  Session& session();
  uint32_t readBest();
  PackageStore& store_;
  LuaGameRuntime& runtime_;
  Preferences legacy_,user_;
  GameChoice choice_{};
  Session builtins_[GameCatalog::BuiltinPackages]{}, users_[PackageStore::Slots]{};
  uint32_t seeds_[GameCatalog::BuiltinPackages]{}, best_=0;
  bool active_=false,legacyOpen_=false,userOpen_=false;
  Result error_=Result::Ok;
};
}
#endif
