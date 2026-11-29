#pragma once
#include <stdint.h>
#include "GameTypes.h"
#include "Config.h"

namespace game {
namespace dinoCfg {
constexpr int SpriteX = 34;
constexpr int SpriteWidth = 23;
constexpr int SpriteHeight = 21;
constexpr float HitLeft = 36.0f;
constexpr float HitRight = 54.0f;
constexpr float HitHeight = 19.0f;
constexpr float Gravity = 420.0f;
constexpr float JumpVelocity = -195.0f;
constexpr float SecondJumpVelocity = -170.0f;
constexpr float TerminalVelocity = 215.0f;
}
constexpr int MaxRocks=5;
struct Rock {
  float x=0;
  int height=15, width=17;
  bool active=false, scored=false;
};
enum class ThreatType:uint8_t { None, Meteor, Alien };
enum class ThreatStage:uint8_t { Idle, Warning, Flying, Done };
struct Threat {
  ThreatType type=ThreatType::None;
  ThreatStage stage=ThreatStage::Idle;
  float clock=0, progress=0;
  float startX=224, startY=21, endX=55, endY=117;
  float x=224, y=21, duration=2.85f, warningDuration=1.25f;
  bool scored=false;
};
extern const LevelInfo DinoLevels[2];
class DinoGame {
public:
  State state=State::Ready;
  uint8_t biome=0;
  float feet=cfg::Ground,vy=0,scroll=0,elapsed=0,deadTime=0,flash=0;
  float dangerCountdown=7.0f;
  uint32_t score=0,best[2]={0,0};
  Rock rocks[MaxRocks];
  Threat threat;
  const LevelInfo& level() const {return DinoLevels[biome];}
  void ready();
  void start();
  void jump();
  void update(float dt);
  uint8_t jumpsUsed() const {return jumpsUsed_;}
  bool grounded() const {return grounded_;}
  bool onRock() const {return onRock_;}
  bool takeRecord(uint8_t& slot,uint32_t& val);
  static void shotPosition(const Threat& t,float progress,float& x,float& y);
#ifdef ARCADE_NATIVE_TEST
  void injectRock(float x,int h,int slot=1,int w=20);
  void testSetFeet(float f,float v=0){feet=f;vy=v;grounded_=false;}
  void testThreat(float targetX,bool alien=false);
  void forceThreatTimer(float t){dangerCountdown=t;}
  void testAdvanceThreat(float dt){updateThreat_(dt);}
#endif
private:
  uint32_t rng_=0xD103F5u;
  bool recordDirty_=false,grounded_=true,onRock_=false;
  uint8_t recordSlot_=0,jumpsUsed_=0;
  uint32_t random_();
  void spawnRock_(float x);
  void createThreat_();
  void updateThreat_(float dt);
  void die_();
};
} // namespace game
