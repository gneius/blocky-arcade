#ifdef ARCADE_LUA_ARCADE
#include "runtime/GameCatalog.h"
#include <cstring>

#include "ArcadeBuiltinSources.h"

namespace arcade::runtime {
namespace {
constexpr uint16_t rgb(uint32_t c) {
  return uint16_t((((c>>19)&31)<<11)|(((c>>10)&63)<<5)|((c>>3)&31));
}
using embedded::builtins;
static_assert(sizeof(builtins)/sizeof(*builtins)==GameCatalog::BuiltinWorlds);
static_assert(embedded::packageCount==GameCatalog::BuiltinPackages);
}
uint8_t GameCatalog::count() const {
  uint8_t count=BuiltinWorlds;
  for(uint8_t i=0;i<IInstalledCatalog::Slots;++i) {
    const auto& e=store_.entry(i);
    if(e.valid) count+=e.manifest.count;
  }
  return count;
}
bool GameCatalog::get(uint8_t index,GameChoice& choice) const {
  if(index<BuiltinWorlds) { choice=builtins[index]; return true; }
  index-=BuiltinWorlds;
  for(uint8_t i=0;i<IInstalledCatalog::Slots;++i) {
    const auto& e=store_.entry(i);
    if(!e.valid) continue;
    if(index>=e.manifest.count) { index-=e.manifest.count; continue; }
    const auto& w=e.manifest.worlds[index];
    choice={e.manifest.id,w.title,w.id,w.id,w.variant,w.orientation,w.controls,255,rgb(0x65E0C5),255,i,nullptr,nullptr};
    return true;
  }
  return false;
}
uint8_t GameCatalog::find(const char* packageId,const char* worldId) const {
  const uint8_t total=count();
  for(uint8_t i=0;i<total;++i) {
    GameChoice c{};
    if(get(i,c)&&std::strcmp(c.packageId,packageId)==0&&std::strcmp(c.worldId,worldId)==0) return i;
  }
  return total;
}
}
#endif
