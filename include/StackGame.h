#pragma once
#include <stdint.h>
#include "GameTypes.h"
namespace game {
constexpr int MaxStackBlocks=64;
struct StackBlock {float x=0,width=0;};
struct StackLevel {const char* title;const char* shortTitle;float speed,maxSpeed;};
extern const StackLevel StackLevels[1];
class StackGame {
public:
  State state=State::Ready;
  uint8_t biome=0; // fixed to 0: Foundry is the only stack environment
  float elapsed=0,deadTime=0,flash=0,scroll=0;
  uint32_t score=0,best[1]={0};
  StackBlock blocks[MaxStackBlocks];
  int count=1;
  StackBlock moving{8,82};
  int direction=1;
  const StackLevel& level()const {return StackLevels[biome];}
  void ready();
  void start();
  void drop();
  void update(float dt);
  float speed()const;
  bool takeRecord(uint8_t& id,uint32_t& value);
#ifdef ARCADE_NATIVE_TEST
  void testSetMoving(float x){moving.x=x;}
#endif
private:
  bool recordDirty_=false;
  uint8_t recordSlot_=0;
  void move_(float dt);
  void die_();
};
}
