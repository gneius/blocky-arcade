#ifdef ARCADE_LUA_ARCADE
#include "runtime/GameCatalog.h"
#include <cstring>

#define EMBEDDED(name,path) \
  extern const uint8_t name##Start[] asm("_binary_games_" path "_main_lua_start"); \
  extern const uint8_t name##End[] asm("_binary_games_" path "_main_lua_end");
EMBEDDED(bird,"blocky_bird")
EMBEDDED(dino,"dino_dash")
EMBEDDED(tower,"tower_stack")
EMBEDDED(tetris,"tetris")
EMBEDDED(shooter,"space_shooter")
EMBEDDED(racer,"traffic_racer")
#undef EMBEDDED

namespace arcade::runtime {
namespace {
constexpr uint16_t rgb(uint32_t c) {
  return uint16_t((((c>>19)&31)<<11)|(((c>>10)&63)<<5)|((c>>3)&31));
}
constexpr auto L=Orientation::Landscape;
constexpr auto P=Orientation::Portrait;
constexpr auto A=ControlProfile::ActionOnly;
constexpr GameChoice builtins[]={
 {"blocky_bird","BIRD MEADOW","b0","bird_meadow",0,L,A,0,rgb(0x8DE873),0,255,birdStart,birdEnd},
 {"blocky_bird","BIRD NETHER","b1","bird_nether",1,L,A,0,rgb(0xFF8658),0,255,birdStart,birdEnd},
 {"dino_dash","DINO BADLANDS","d0","dino_badlands",0,L,A,1,rgb(0xF9B56A),1,255,dinoStart,dinoEnd},
 {"dino_dash","DINO MOONBASE","d2","dino_moonbase",1,L,A,1,rgb(0x95ECB6),1,255,dinoStart,dinoEnd},
 {"tower_stack","TOWER FOUNDRY","t0","tower_foundry",0,L,A,2,rgb(0xF781E6),2,255,towerStart,towerEnd},
 {"tetris","TETRIS","tet","classic_tetris",0,P,ControlProfile::Tetris,3,rgb(0x74B7FF),3,255,tetrisStart,tetrisEnd},
 {"space_shooter","SPACE SHOOTER","sh0","space_shooter",0,P,ControlProfile::Shooter,4,rgb(0x53E3DB),4,255,shooterStart,shooterEnd},
 {"traffic-racer","TRAFFIC RACER","rc0","highway_sprint",0,P,ControlProfile::Racing,5,rgb(0xFFD45B),5,255,racerStart,racerEnd}
};
static_assert(sizeof(builtins)/sizeof(*builtins)==GameCatalog::BuiltinWorlds);
}
uint8_t GameCatalog::count() const {
  uint8_t count=BuiltinWorlds;
  for(uint8_t i=0;i<PackageStore::Slots;++i) {
    const auto& e=store_.entry(i);
    if(e.valid) count+=e.manifest.count;
  }
  return count;
}
bool GameCatalog::get(uint8_t index,GameChoice& choice) const {
  if(index<BuiltinWorlds) { choice=builtins[index]; return true; }
  index-=BuiltinWorlds;
  for(uint8_t i=0;i<PackageStore::Slots;++i) {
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
