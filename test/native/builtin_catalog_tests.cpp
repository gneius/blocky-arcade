#include "runtime/GameCatalog.h"
#include <cassert>
#include <cstring>
#include <iostream>
using namespace arcade::runtime;
class EmptyCatalog final : public IInstalledCatalog {
  PackageEntry empty_{};
public:
  bool mounted() const override { return true; }
  size_t freeBytes() const override { return 0; }
  const PackageEntry& entry(uint8_t) const override { return empty_; }
};
int main() {
  EmptyCatalog empty;
  GameCatalog catalog(empty);
  const char* titles[]={"BIRD MEADOW","BIRD NETHER","DINO BADLANDS","DINO MOONBASE",
                         "TOWER FOUNDRY","TETRIS","SPACE SHOOTER","TRAFFIC RACER","BRICK BLASTER","BEAT RUSH","DRAGON RIDER","PENGUIN POST","POWER & FLOW"};
  const char* keys[]={"b0","b1","d0","d2","t0","tet","sh0","rc0","classic","classic","hidden_world","classic","classic"};
  const char* ids[]={"bird_meadow","bird_nether","dino_badlands","dino_moonbase",
                      "tower_foundry","classic_tetris","space_shooter","highway_sprint","classic","classic","hidden_world","classic","classic"};
  const char* packages[]={"blocky_bird","blocky_bird","dino_dash","dino_dash",
                           "tower_stack","tetris","space_shooter","traffic-racer","brick_blaster","beat_rush","dragon_rider","penguin_post","power_flow"};
  const uint8_t groups[]={0,0,1,1,2,3,4,5,6,7,8,9,10};
  const uint32_t colors[]={0x8DE873,0xFF8658,0xF9B56A,0x95ECB6,0xF781E6,0x74B7FF,0x53E3DB,0xFFD45B,0x57CFF7,0xF5C85D,0xFF955E,0x67CBFF,0x65E0C5};
  const ControlProfile profiles[]={ControlProfile::ActionOnly,ControlProfile::ActionOnly,ControlProfile::ActionOnly,ControlProfile::ActionOnly,ControlProfile::ActionOnly,ControlProfile::Tetris,ControlProfile::Shooter,ControlProfile::Racing,ControlProfile::Shooter,ControlProfile::Rhythm,ControlProfile::Tetris,ControlProfile::Shooter,ControlProfile::Rhythm};
  assert(catalog.count()==13&&GameCatalog::BuiltinPackages==11);
  for(uint8_t i=0;i<catalog.count();++i) {
    GameChoice c{};
    assert(catalog.get(i,c)&&c.isBuiltin()&&c.builtin==groups[i]&&c.icon==groups[i]);
    assert(std::strcmp(c.title,titles[i])==0&&std::strcmp(c.scoreKey,keys[i])==0);
    assert(std::strcmp(c.worldId,ids[i])==0&&std::strcmp(c.packageId,packages[i])==0);
    assert(c.variant==unsigned(i==1||i==3));
    assert(c.orientation==(i<5?Orientation::Landscape:Orientation::Portrait));
    assert(c.controls==profiles[i]);
    assert(c.legacyScores==(i<8));
    assert(package::reserved(c.packageId));
    const auto color=colors[i];
    assert(c.accent==uint16_t((((color>>19)&31)<<11)|(((color>>10)&63)<<5)|((color>>3)&31)));
    assert(c.start&&c.end>c.start&&c.end-c.start<=32768);
    assert(catalog.find(c.packageId,c.worldId)==i);
  }
  std::cout<<"PASS generated built-in metadata retains all thirteen built-in menu entries\n";
}
